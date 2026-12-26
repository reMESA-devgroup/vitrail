/* SPDX-License-Identifier: MIT */
#include "vitrail_nir_candidate.h"
#include "nir.h"
#include "nir_builder.h"
#include <stdint.h>
#include <string.h>

/* This file is an independently usable subset of the original Vitrail
 * NIR candidate normalization work. It contains no GPU binary grammar.
 */
static bool
promote_candidate_locals(nir_shader *shader)
{
   /* Unrolling can turn array subscripts into constants only after the
    * frontend's initial SSA promotion. Let Mesa promote those local
    * loads/stores again; unresolved aliases remain as derefs and are
    * rejected by the native single-block compiler. No scratch memory
    * addressing or dynamic load encoding is fabricated here.
    */
   if (!shader->info.io_lowered)
      return false;
   bool locals = false;
   nir_foreach_function_impl(impl, shader) {
      if (!impl->structured)
         return false;
      nir_foreach_variable_in_list(var, &impl->locals) {
         if (var->data.mode != nir_var_function_temp ||
             var->constant_initializer || var->pointer_initializer)
            return false;
         locals = true;
      }
   }
   if (!locals)
      return false;
   bool progress = nir_opt_deref(shader);
   progress |= nir_lower_vars_to_ssa(shader);
   progress |= nir_copy_prop(shader);
   progress |= nir_opt_dce(shader);
   progress |= nir_remove_dead_variables(shader, nir_var_function_temp, NULL);
   return progress;
}

/* Fixed-loop unrolling can reveal the constant column of a matrix input
 * or element of a varying array after initial IO lowering. Normalize only
 * the three ordinary float32 IO instructions admitted by this compiler.
 * Preserve both IO semantic and Gallium fetch slot: the offset changes both.
 * Runtime indexing, invalid offsets, and special IO stay fail-closed.
 */
static bool
fold_constant_candidate_io(nir_shader *shader, unsigned slot_limit)
{
   if (!shader->info.io_lowered ||
       (shader->info.stage != MESA_SHADER_VERTEX &&
        shader->info.stage != MESA_SHADER_FRAGMENT))
      return false;
   bool progress = false;
   nir_foreach_function_impl(impl, shader) {
      bool changed = false;
      nir_foreach_block(block, impl) {
         nir_foreach_instr_safe(instr, block) {
            if (instr->type != nir_instr_type_intrinsic)
               continue;
            nir_intrinsic_instr *io = nir_instr_as_intrinsic(instr);
            const bool load = io->intrinsic == nir_intrinsic_load_input ||
               io->intrinsic == nir_intrinsic_load_interpolated_input;
            const bool store = io->intrinsic == nir_intrinsic_store_output &&
               shader->info.stage == MESA_SHADER_VERTEX;
            if (!load && !store)
               continue;
            if ((load && (io->def.bit_size != 32 ||
                          nir_intrinsic_dest_type(io) != nir_type_float32)) ||
                (store && (nir_src_bit_size(io->src[0]) != 32 ||
                           nir_intrinsic_src_type(io) != nir_type_float32)) ||
                (nir_intrinsic_has_range(io) && nir_intrinsic_range(io) > 1))
               continue;
            nir_io_semantics sem = nir_intrinsic_io_semantics(io);
            nir_io_semantics expected = {.location = sem.location,
                                         .num_slots = sem.num_slots};
            expected.medium_precision = sem.medium_precision;
            if (memcmp(&sem, &expected, sizeof(sem)) ||
                !sem.num_slots)
               continue;
            nir_src *offset = nir_get_io_offset_src(io);
            if (!offset || !nir_src_is_const(*offset) ||
                offset->ssa->bit_size != 32 ||
                offset->ssa->num_components != 1)
               continue;
            const uint64_t off = nir_src_as_uint(*offset);
            const unsigned limit = load && shader->info.stage == MESA_SHADER_VERTEX ?
               VERT_ATTRIB_MAX : NUM_TOTAL_VARYING_SLOTS;
            const uint64_t slot = (uint64_t)nir_intrinsic_base(io) + off;
            const uint64_t loc = (uint64_t)sem.location + off;
            if (off >= sem.num_slots || loc >= limit || slot >= slot_limit ||
                (!off && sem.num_slots == 1))
               continue;
            sem.location = (unsigned)loc;
            sem.num_slots = 1;
            nir_intrinsic_set_io_semantics(io, sem);
            nir_intrinsic_set_base(io, (unsigned)slot);
            if (off) {
               nir_builder b = nir_builder_at(nir_before_instr(instr));
               nir_src_rewrite(offset, nir_imm_int(&b, 0));
            }
            changed = true;
         }
      }
      if (changed)
         nir_progress(true, impl, nir_metadata_control_flow);
      progress |= changed;
   }
   return progress;
}

/* A small indirect input array can be lowered without indirect GPU
 * addressing: materialize only its declared direct IO slots and choose
 * the element with the ordinary SSA select tree. This is bounded NIR
 * lowering, not a new PDS/PA contract. The existing exact integer compare,
 * shader register and transport checks still decide whether it can execute.
 */
static bool
lower_candidate_input_index(nir_shader *shader, unsigned slot_limit)
{
   if (!shader->info.io_lowered ||
       (shader->info.stage != MESA_SHADER_VERTEX &&
        shader->info.stage != MESA_SHADER_FRAGMENT))
      return false;
   bool progress = false;
   unsigned budget = 8;
   nir_foreach_function_impl(impl, shader) {
      bool changed = false;
      nir_foreach_block(block, impl) {
         nir_foreach_instr_safe(instr, block) {
            if (!budget || instr->type != nir_instr_type_intrinsic)
               continue;
            nir_intrinsic_instr *io = nir_instr_as_intrinsic(instr);
            if (io->intrinsic != nir_intrinsic_load_input &&
                io->intrinsic != nir_intrinsic_load_interpolated_input)
               continue;
            nir_io_semantics sem = nir_intrinsic_io_semantics(io);
            nir_io_semantics expected = {.location = sem.location,
                                         .num_slots = sem.num_slots,
                                         .medium_precision = sem.medium_precision};
            if (sem.num_slots < 2 || sem.num_slots > 4 ||
                memcmp(&sem, &expected, sizeof(sem)) ||
                io->def.bit_size != 32 ||
                nir_intrinsic_dest_type(io) != nir_type_float32 ||
                !io->num_components || io->num_components > 4 ||
                io->def.num_components != io->num_components ||
                nir_intrinsic_component(io) > 4u - io->num_components ||
                (nir_intrinsic_has_range(io) && nir_intrinsic_range(io) > 1))
               continue;
            const unsigned oi = nir_get_io_offset_src_number(io);
            nir_src index = io->src[oi];
            if (nir_src_is_const(index) || !index.ssa ||
                index.ssa->bit_size != 32 || index.ssa->num_components != 1)
               continue;
            const unsigned limit = shader->info.stage == MESA_SHADER_VERTEX ?
               VERT_ATTRIB_MAX : NUM_TOTAL_VARYING_SLOTS;
            const uint64_t end = (uint64_t)nir_intrinsic_base(io) + sem.num_slots;
            if ((uint64_t)sem.location + sem.num_slots > limit ||
                end > slot_limit)
               continue;
            nir_builder b = nir_builder_at(nir_before_instr(instr));
            nir_def *zero = nir_imm_int(&b, 0);
            nir_def *values[4];
            const unsigned count = sem.num_slots;
            for (unsigned j = 0; j < count; j++) {
               nir_intrinsic_instr *direct =
                  nir_intrinsic_instr_create(shader, io->intrinsic);
               direct->num_components = io->num_components;
               nir_def_init(&direct->instr, &direct->def,
                            io->num_components, 32);
               nir_intrinsic_copy_const_indices(direct, io);
               for (unsigned k = 0;
                    k < nir_intrinsic_infos[io->intrinsic].num_srcs; k++)
                  direct->src[k] = nir_src_for_ssa(k == oi ? zero : io->src[k].ssa);
               nir_io_semantics mapped = sem;
               mapped.location += j;
               mapped.num_slots = 1;
               nir_intrinsic_set_io_semantics(direct, mapped);
               nir_intrinsic_set_base(direct, nir_intrinsic_base(io) + j);
               nir_builder_instr_insert(&b, &direct->instr);
               values[j] = &direct->def;
            }
            /* The choice outside the declared array is unspecified by GLSL.
             * Every possible selected value still comes from a valid slot.
             */
            nir_def *selected =
               nir_select_from_ssa_def_array(&b, values, count, index.ssa);
            nir_def_rewrite_uses(&io->def, selected);
            nir_instr_remove(instr);
            changed = true;
            --budget;
         }
      }
      if (changed)
         nir_progress(true, impl, nir_metadata_control_flow);
      progress |= changed;
   }
   return progress;
}

bool
vitrail_nir_normalize_candidate(nir_shader *shader, unsigned slot_limit)
{
   if (!shader || !shader->options || !shader->info.io_lowered ||
       (shader->info.stage != MESA_SHADER_VERTEX &&
        shader->info.stage != MESA_SHADER_FRAGMENT) ||
       !slot_limit || slot_limit > 128 ||
       shader->options->max_unroll_iterations > 16)
      return false;

   nir_function_impl *entry = nir_shader_get_entrypoint(shader);
   if (!entry || !entry->structured)
      return false;
   nir_foreach_function_impl(impl, shader) {
      if (impl != entry)
         return false;
   }

   const nir_opt_peephole_select_options select = {
      .limit = 64,
      .indirect_load_ok = false,
      .expensive_alu_ok = true,
      .discard_ok = false,
   };

   bool total = false, io_changed = false;
   for (unsigned i = 0; i < 8; i++) {
      bool progress = nir_copy_prop(shader);
      progress |= nir_opt_constant_folding(shader);
      progress |= nir_opt_dead_cf(shader);
      progress |= nir_opt_if(shader, nir_opt_if_optimize_phi_true_false);
      progress |= nir_opt_remove_phis(shader);
      progress |= nir_opt_cse(shader);
      if (shader->options->max_unroll_iterations)
         progress |= nir_opt_loop_unroll(shader);
      progress |= nir_opt_constant_folding(shader);
      progress |= promote_candidate_locals(shader);
      const bool folded = fold_constant_candidate_io(shader, slot_limit);
      const bool indexed = lower_candidate_input_index(shader, slot_limit);
      progress |= folded || indexed;
      io_changed |= folded || indexed;
      progress |= nir_opt_peephole_select(shader, &select);
      progress |= nir_opt_shrink_vectors(shader, false);
      progress |= nir_opt_undef(shader);
      progress |= nir_lower_undef_to_zero(shader);
      progress |= nir_opt_dce(shader);
      total |= progress;
      if (!progress)
         break;
   }
   if (io_changed)
      nir_shader_gather_info(shader, entry);
   return total;
}

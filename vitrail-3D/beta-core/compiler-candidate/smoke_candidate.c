/* SPDX-License-Identifier: MIT */
#include "vitrail_nir_candidate.h"
#include "nir.h"
#include "nir_builder.h"
#include "compiler/glsl_types.h"
#include "util/ralloc.h"
#include <stdio.h>

static nir_shader *
make_shader(void)
{
   static const nir_shader_compiler_options opts = {
      .max_unroll_iterations = 16,
   };
   nir_builder b = nir_builder_init_simple_shader(MESA_SHADER_VERTEX,
                                                   &opts, "candidate input");
   b.shader->info.io_lowered = true;
   b.shader->num_inputs = 5;
   b.shader->num_outputs = 1;

   nir_def *zero = nir_imm_int(&b, 0);
   nir_def *x = nir_load_input(&b, 1, 32, zero,
       .base = 0, .component = 0, .dest_type = nir_type_float32,
       .io_semantics = (nir_io_semantics){
          .location = VERT_ATTRIB_GENERIC0, .num_slots = 1});
   nir_def *index = nir_f2i32(&b, nir_fmul_imm(&b, nir_fsat(&b, x), 3.0f));
   nir_def *value = nir_load_input(&b, 1, 32, index,
       .base = 1, .component = 0, .dest_type = nir_type_float32,
       .io_semantics = (nir_io_semantics){
          .location = VERT_ATTRIB_GENERIC1, .num_slots = 4});
   nir_def *pos = nir_vec4(&b, value, nir_imm_float(&b, 0.0f),
                           nir_imm_float(&b, 0.0f), nir_imm_float(&b, 1.0f));
   nir_store_output(&b, pos, zero, .base = 0, .component = 0,
      .src_type = nir_type_float32, .write_mask = 15,
      .io_semantics = (nir_io_semantics){
         .location = VARYING_SLOT_POS, .num_slots = 1});
   nir_shader_gather_info(b.shader, b.impl);
   return b.shader;
}

static bool
check(nir_shader *shader, unsigned allowed_slots, bool expect_direct)
{
   vitrail_nir_normalize_candidate(shader, allowed_slots);
   unsigned actual = 0, unresolved = 0;
   nir_foreach_function_impl(impl, shader) {
      nir_foreach_block(block, impl) {
         nir_foreach_instr(instr, block) {
            if (instr->type != nir_instr_type_intrinsic)
               continue;
            nir_intrinsic_instr *io = nir_instr_as_intrinsic(instr);
            if (io->intrinsic != nir_intrinsic_load_input)
               continue;
            if (!nir_src_is_const(io->src[0])) {
               unresolved++;
               continue;
            }
            const unsigned slot = nir_intrinsic_base(io);
            if (slot >= 1 && slot <= 4) {
               const nir_io_semantics sem = nir_intrinsic_io_semantics(io);
               if (sem.location != VERT_ATTRIB_GENERIC0 + slot ||
                   sem.num_slots != 1 || nir_src_as_uint(io->src[0]))
                  return false;
               actual |= 1u << (slot - 1);
            }
         }
      }
   }
   printf("limit=%u direct_mask=%#x unresolved=%u\n",
          allowed_slots, actual, unresolved);
   return expect_direct ? (actual == 15 && !unresolved) :
                          (!actual && unresolved == 1);
}

int main(void)
{
   glsl_type_singleton_init_or_ref();
   nir_shader *a = make_shader(), *b = make_shader();
   const bool good = check(a, 8, true);
   const bool guard = check(b, 2, false);
   ralloc_free(a);
   ralloc_free(b);
   glsl_type_singleton_decref();
   if (!good || !guard) {
      puts("FAIL");
      return 1;
   }
   puts("PASS: declared-slot expansion and bound refusal");
   return 0;
}

/* SPDX-License-Identifier: MIT */
#ifndef REMESA_TEXTURE_BINDING_H
#define REMESA_TEXTURE_BINDING_H
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#define REMESA_TEXTURE_STORAGE_LEVELS 32u
struct pipe_screen;
struct pipe_resource;
struct pipe_sampler_view;
struct remesa_texture_binding_bank;
/* Calls and Gallium's non-atomic sampler-view references are serialized by
 * their frontend owner. This module does not add a second GPU ownership model. */
/* Host layout admission, not SGX texture descriptor bytes. The resource cookie
 * identifies one frontend allocation lifetime, not a kernel generation or a
 * proof of GPU visibility. Query must reject quarantined/foreign resources. */
struct remesa_texture_storage {
   uint64_t resource_cookie;
   size_t bytes;
   uint32_t stride;
   size_t offset;
   uint32_t width, height, levels;
   /* Frontend content revision. It is independent of provider cache epochs,
    * and must advance when a CPU write or authenticated writer completes.
    * Zero represents an allocation with no completed frontend write. */
   uint64_t content_epoch;
};
/* Query an absolute resource mip level. bytes covers the entire allocation;
 * offset/stride/dimensions select one retained linear image in that backing. */
typedef int (*remesa_texture_storage_query)(void *, struct pipe_resource *,
                                            unsigned,
                                            struct remesa_texture_storage *);
typedef void *(*remesa_texture_binding_alloc)(void *, size_t);
typedef void (*remesa_texture_binding_free)(void *, void *);
struct remesa_texture_binding_bank *remesa_texture_binding_create(
   struct pipe_screen *, remesa_texture_storage_query, void *query_user,
   remesa_texture_binding_alloc, remesa_texture_binding_free, void *alloc_user);
/* Drops every bound reference and closes admission. External Gallium view
 * references remain valid. Their resource and destruction proxy retain the
 * bank until the final reference drops, independently of the real context.
 * Caller must discard its bank pointer after close. */
void remesa_texture_binding_close(struct remesa_texture_binding_bank *);
int remesa_texture_view_create(struct remesa_texture_binding_bank *,
                               struct pipe_resource *,
                               const struct pipe_sampler_view *,
                               struct pipe_sampler_view **);
/* Called by Gallium's destructor at reference count zero. Pointer membership
 * is checked before dereferencing: foreign/stale pointers are rejected. */
int remesa_texture_view_destroy(struct remesa_texture_binding_bank *,
                                struct pipe_sampler_view *);
int remesa_texture_views_bind(struct remesa_texture_binding_bank *,
                              unsigned stage, unsigned start, unsigned count,
                              unsigned trailing,
                              struct pipe_sampler_view *const *);
/* Empty bindings only. Successful metadata creation never admits GPU sampling.
 * Revalidates owned backing/cookies before reporting the unsupported draw. */
/* Borrow the sole fragment slot0 view after validating its retained resource.
 * No additional reference or sampling admission; externally serialize until
 * the caller retains its backend resource. Other stages/slots and multi-level
 * backing refuse here. Explicit level metadata queries remain available. */
int remesa_texture_fragment0_view(struct remesa_texture_binding_bank *,
                                  const struct pipe_sampler_view **);
int remesa_texture_draw_admit(struct remesa_texture_binding_bank *);
int remesa_texture_view_storage(struct remesa_texture_binding_bank *,
                                const struct pipe_sampler_view *,
                                struct remesa_texture_storage *);
int remesa_texture_view_level_storage(struct remesa_texture_binding_bank *,
                                      const struct pipe_sampler_view *,
                                      unsigned absolute_level,
                                      struct remesa_texture_storage *);
int remesa_texture_fragment_view(struct remesa_texture_binding_bank *,
                                 unsigned slot,
                                 const struct pipe_sampler_view **);
/* Diagnostic only: does not query storage or construct a lazy shadow. */
__attribute__((visibility("hidden")))
int remesa_texture_fragment_presence(const struct remesa_texture_binding_bank *,
                                     unsigned slot, unsigned *format);

/* Read-only, synchronous diagnostic snapshot of an owned binding. No VA,
 * no persistent reference or launch grant. The supplied query MUST NOT
 * allocate/map/sync or materialize lazy storage. All view levels are
 * checked against the live retained layout and current monotonic epoch.
 * Caller serializes the context and uses backing only during this call. */
struct remesa_texture_binding_snapshot {
   const struct pipe_resource *backing;
   unsigned format, target, swizzle[4], first_level,last_level,levels;
   struct remesa_texture_storage level[REMESA_TEXTURE_STORAGE_LEVELS];
};
/* Check internal output overlap with this live bank, any view and its
 * resource base. The screen also checks the entire concrete resource. */
bool remesa_texture_binding_output_valid(const struct remesa_texture_binding_bank *,
                                         const void *,size_t);
int remesa_texture_fragment_capture(struct remesa_texture_binding_bank *,
                                     unsigned slot,
                                     remesa_texture_storage_query peek,
                                     void *peek_user,
                                     struct remesa_texture_binding_snapshot *);

#endif

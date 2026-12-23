/* SPDX-License-Identifier: GPL-2.0-only */
/* Kernel-internal reservation synchronization for the synchronous typed
 * copy candidate. No userspace admission is implied. A possibly issued job
 * retains an unsignalled fence and its backing until proven safe recovery.
 * No mutex is carried across ioctl/task boundaries. */
#ifndef REMESA_RENDER_SYNC_TEST
#include <linux/dma-fence.h>
#include <linux/dma-resv.h>
#include <linux/module.h>
#endif
struct remesa_render_fence {
 struct dma_fence base;
 spinlock_t lock;
};
static const char *remesa_copy_fence_driver(struct dma_fence *f){(void)f;return "remesa";}
static const char *remesa_copy_fence_timeline(struct dma_fence *f){(void)f;return "private-2d-copy";}
static void remesa_copy_fence_release(struct dma_fence *f)
{
 /* An exported sync_file may outlive both GEM objects. Pin module text
  * until the last reference has released this fence's callbacks. */
 dma_fence_free(f);module_put(THIS_MODULE);
}
static const struct dma_fence_ops remesa_copy_fence_ops={
 .get_driver_name=remesa_copy_fence_driver,
 .get_timeline_name=remesa_copy_fence_timeline,
 .release=remesa_copy_fence_release,
};
static struct dma_fence *remesa_copy_fence_alloc(void)
{
 struct remesa_render_fence *f=kzalloc(sizeof(*f),GFP_KERNEL);
 if(!f)return ERR_PTR(-ENOMEM);
 if(!try_module_get(THIS_MODULE)){kfree(f);return ERR_PTR(-ENODEV);}
 spin_lock_init(&f->lock);
 dma_fence_init(&f->base,&remesa_copy_fence_ops,&f->lock,dma_fence_context_alloc(1),1);
 return &f->base;
}
/* Both local GEMs are retained by the loan. No imported attachment is
 * admitted. Conservative non-blocking acquisition of both reservation locks
 * avoids deadlock with unrelated PRIME/KMS locking and no waiting occurs
 * with the MMU writer or the IRQ lock held. The user can retry only an
 * ordinary pre-issue busy rejection, not a possibly issued operation. */
static int remesa_copy_sync_publish(struct remesa_render_mmu_loan *loan)
{
 struct dma_resv *src,*dst;struct dma_fence *f;int ret;
 if(!loan||loan->count!=2||loan->fence||!loan->objects[0]||!loan->objects[1])return -EINVAL;
 src=loan->objects[0]->resv;dst=loan->objects[1]->resv;
 if(!src||!dst||src==dst)return -EACCES;
 f=remesa_copy_fence_alloc();if(IS_ERR(f))return PTR_ERR(f);
 if(!dma_resv_trylock(src)){ret=-EBUSY;goto drop;}
 if(!dma_resv_trylock(dst)){ret=-EBUSY;goto unlock_src;}
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
 if(!dma_resv_test_signaled(src,dma_resv_usage_rw(false))||
    !dma_resv_test_signaled(dst,dma_resv_usage_rw(true))){ret=-EBUSY;goto unlock;}
 ret=dma_resv_reserve_fences(src,1);if(ret)goto unlock;
 ret=dma_resv_reserve_fences(dst,1);if(ret)goto unlock;
 dma_resv_add_fence(src,f,DMA_RESV_USAGE_READ);
 dma_resv_add_fence(dst,f,DMA_RESV_USAGE_WRITE);
#else
 if(!dma_resv_test_signaled_rcu(src,false)||!dma_resv_test_signaled_rcu(dst,true)){
  ret=-EBUSY;goto unlock;
 }
 ret=dma_resv_reserve_shared(src,1);if(ret)goto unlock;
 dma_resv_add_shared_fence(src,f);
 dma_resv_add_excl_fence(dst,f);
#endif
 loan->fence=f;ret=0;
 unlock:dma_resv_unlock(dst);
 unlock_src:dma_resv_unlock(src);
 drop:if(ret)dma_fence_put(f);return ret;
}
static void remesa_copy_sync_finish(struct remesa_render_mmu_loan *loan,int result,bool uncertain)
{
 if(!loan->fence||uncertain)return;
 if(result)dma_fence_set_error(loan->fence,result);
 dma_fence_signal(loan->fence);dma_fence_put(loan->fence);loan->fence=NULL;
}

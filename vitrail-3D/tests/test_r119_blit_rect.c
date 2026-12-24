/* SPDX-License-Identifier: MIT; exact integer rectangle clipping oracle. */
#include "../vitrail_blit_rect.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(v) do{if(!(v)){fprintf(stderr,"failed line=%d\n",__LINE__);return 1;}}while(0)
int main(void)
{
    unsigned long cases=0;
    for(int s=-5;s<=5;s++)for(int d=-5;d<=5;d++)
    for(int n=-5;n<=5;n++)for(unsigned sw=0;sw<=5;sw++)
    for(unsigned dw=0;dw<=5;dw++)for(unsigned a=0;a<=5;a++)
    for(unsigned b=a;b<=5;b++){
        struct remesa_blit_axis q;
        CHECK(!remesa_blit_axis_clip(s,d,n,n,sw,dw,true,a,b,&q));
        int ss=s,dd=d,nn=n;
        if(nn<0){ss+=nn;dd+=nn;nn=-nn;}
        unsigned count=0,firsts=0,firstd=0;
        for(int j=0;j<nn;j++)if(ss+j>=0&&ss+j<(int)sw&&dd+j>=0&&dd+j<(int)dw&&dd+j>=(int)a&&dd+j<(int)b){
            if(!count){firsts=ss+j;firstd=dd+j;}count++;
        }
        CHECK(q.length==count&&(!count||(q.source==firsts&&q.destination==firstd)));
        cases++;
    }
    struct remesa_blit_axis q;
    CHECK(remesa_blit_axis_clip(0,0,1,-1,32,32,false,0,0,&q)==EINVAL);
    CHECK(remesa_blit_axis_clip(0,0,1,2,32,32,false,0,0,&q)==EINVAL);
    CHECK(remesa_blit_axis_clip(0,0,1,1,32,32,true,2,1,&q)==EINVAL);
    CHECK(!remesa_blit_axis_clip(INT_MIN,INT_MAX,INT_MAX,INT_MAX,8,8,false,0,0,&q)&&!q.length);
    CHECK(!remesa_blit_axis_clip(INT_MAX,INT_MAX,INT_MIN,INT_MIN,32,32,false,0,0,&q)&&q.length==32&&q.source==0&&q.destination==0);
    printf("PASS R119 clipped translation %lu exhaustive cases + extremes/errors\n",cases);
    return 0;
}

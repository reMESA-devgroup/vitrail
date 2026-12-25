#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exact analytical examples from the Vitrail DDK.
No device access, renderer or native instruction encoding. These are numerical
reference calculations for manual verification, not conformance tests.
"""
from fractions import Fraction as F
from math import ceil

def span(offset, width, height, pitch, cpp):
    assert width > 0 and height > 0 and pitch >= width * cpp
    return offset + (height - 1) * pitch + width * cpp

def edges(a,b,p):
    return (b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0])

def mip_texels(w,h):
    total=0
    while True:
        total += w*h
        if w==h==1:
            return total
        w,h=max(w//2,1),max(h//2,1)

def perspect(weights, attributes, ws):
    return sum((l*a/w for l,a,w in zip(weights,attributes,ws)), F(0)) / sum((l/w for l,w in zip(weights,ws)), F(0))

def masked(old,new,mask):
    return (old & ~mask) | (new & mask)

def main():
    checks=[
      ("triangle-list", 6*2, 12),
      ("triangle-strip", [(0,1,2),(2,1,3),(2,3,4)], [(i+1,i,i+2) if i%2 else (i,i+1,i+2) for i in range(3)]),
      ("triangle-fan", [(0,1,2),(0,2,3),(0,3,4)], [(0,i,i+1) for i in range(1,4)]),
      ("indexed", [i-4 for i in (4,6,5)],[0,2,1]),
      ("vertices", span(16,1,3,32,8)-16,72),
      ("primitive-assembly", 8//3,2),
      ("viewport", (8+(F(-1,2)+1)*32,4+(F(1,2)+1)*16),(24,28)),
      ("clipping", (F(0)+F(1,2)*(2-0),F(0)+F(1,2)*(1-0)),(1,F(1,2))),
      ("culling", edges((0,0),(4,0),(0,4)),16),
      ("scissor", (35*37,64*64-35*37),(1295,2801)),
      ("subpixel", F(1,16),F(625,10000)),
      ("interpolation", perspect([F(1,3)]*3,[0,0,1],[1,1,2]),F(1,5)),
      ("depth-range", F(1,4)+(F(-1,2)+1)/2*F(1,2),F(3,8)),
      ("stencil", masked(0xA5,0x3C,0x0F),0xAC),
      ("blending", (F(1,4),0,F(3,4)),(F(1,4),0,F(3,4))),
      ("readpixels", span(0,5,2,16,3),31),
      ("texture-image", span(0,64,32,256,4),8192),
      ("texture-update", span(0,3,2,16,4),28),
      ("texture-cube", (512*256*4,6*64*64*4),(524288,98304)),
      ("texture-mip", 4*mip_texels(64,32),10924),
      ("texture-npot", 4*mip_texels(3,5),72),
      ("texture-pvrtc", 16*16*4//8,128),
      ("texture-float", 32*16*4*2,4096),
      ("texture-multi", tuple(a*b for a,b in zip((1,F(1,2),0),(F(1,2),1,1))),(F(1,2),F(1,2),0)),
      ("vs", 2*F(1,4)+F(1,4),F(3,4)),
      ("arithmetic", F(1,4)*F(1,2)+F(1,8),F(1,4)),
      ("uniforms", 3*4*4,48),
      ("ta", ceil(1280/32)*ceil(800/32),1000), # hypothetical tile size
      ("isp", tuple(edges(a,b,(1,1)) for a,b in [((0,0),(4,0)),((4,0),(0,4)),((0,4),(0,0))]),(4,8,4)),
      ("pbe", span(0,64,64,320,4),20416),
      ("scene", 144+24*2+32,224),
      ("register-map", 32768//4,8192),
      ("mmu", ((0x01234567>>22)&1023,(0x01234567>>12)&1023,0x01234567&4095),(4,0x234,0x567)),
      ("layout", span(0,1280,800,5184,4),4147136),
      ("clipped-resolve",35*37*4,5180),
      ("mask", (masked(0xAA112233,0xBB445566,0x00FFFFFF),masked(0xAA112233,0xBB445566,0xFF000000)),(0xAA445566,0xBB112233)),
      ("zero-copy",1280*720*3//2,1382400),
      ("h264",ceil(1280/16)*ceil(720/16),3600),
      ("entropy",520*2,1040),
      ("nv12", (1280*720,1280*720//2),(921600,460800)),
      ("ddr",1280*800*4*60,245760000),
      ("matrix-stack",(1*3+2,(1+2)*3),(5,9)),
      ("evaluator",F(1,4)*8,2)
    ]
    for name,actual,expected in checks:
        assert actual==expected,(name,actual,expected)
    print(f"PASS {len(checks)} exact analytical examples; no GPU or API conformance claim.")

if __name__=="__main__":
    main()


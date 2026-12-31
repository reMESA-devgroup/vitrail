# Vitrail

Vitrail is an independent open-source graphics driver project for Intel GMA 500 (Poulsbo / PowerVR SGX535) on Linux

I started this project because my Dell Inspiron Mini 12 is fucking awesome 😄

Most of the development is done on my Samsung Galaxy Tab S7, and hardware testing is done on the Mini 12.

We also use an Acer Aspire 3 (just for storage because this thing can't even run Pou) and an Intel Core 2 Extreme (overclocked, yesss)

Disclaimer: the project is serious, the readme is not💀

## Current status

**reMESA Vitrail Beta 1.0 — graphics source review (25 December 2026).**

This branch contains the Beta 1.0 3D/2D source review, kernel ownership and UAPI selections, video review material, and the DDK. The private development runtime remains further ahead. This is a source release for developers, not a standalone installable driver. The remaining native command producers need source review.

The PhantomX is coming.... with 3

Hardware-accelerated 2D copies, advanced 3D rendering, H.264 decoding and Overlay2 video presentation have already been demonstrated on real hardware.

The driver is still under development and isn't ready for everyday use yet👀.

## Goals

1. Create a usable driver for gma500 and sgx544 (although the one in my private branch is already... um... it is...)
2. Get them to manufacture more batteries for the Mini12 so I can buy one (and thanks to the Bic Camera salesman at the Hamamatsu store in 2008 for selling the Mini12 back then) 
Fun fact: my Logicool GTFORCE (Initial D Special Stage edition) also came from Japan, it's one of my favorite toys to play with in mini12, but it's not relevant to the driver  

I'm also researching other PowerVR SGX GPUs, including the SGX544

## Documentation

- [Beta 1.0 3D implementation, part by part](vitrail-3D/beta-core/README.md)
- [Beta 1.0 2D implementation and command reference](vitrail-2d/beta-core/README.md)
- [Vitrail hardware datasheets and errata](vitrail_ddk/beta-1/README.md)

- [Build and integration status](BUILD.md)
- [Testing and qualification](TESTING.md)
- [Selected R110 source snapshot](SOURCE-SNAPSHOT.md)
- [Contributing](CONTRIBUTING.md)
- [License and notices](NOTICE.md)
- [Security and private reporting](SECURITY.md)

- [Architecture and data flow diagrams](ARCHITECTURE-DFD.md)
- [Building an independent SGX535 driver](vitrail-3D/BUILDING-AN-SGX-DRIVER.md)
- [Building an independent MSVDX driver](vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md)
- [Vitrail DDK developer guide](vitrail_ddk/README.md)
- [Live interactive Vitrail DDK](https://remesa-nightly-vitrail-ddk.tunedgiraffe2048.chatgpt.site/) — explore the hardware, draw pipeline, boards and operation atlas.
- [Build your own driver: hands-on implementation lab](vitrail_ddk/docs/implementation-lab.md) — runnable public C contracts and reproducible checks.

- [Project provenance](PROVENANCE.md)
- [Mesa integration](MESA-PROVENANCE.md)
- [MSVDX and firmware](MSVDX-PROVENANCE.md)

WARNING: This repository and the ddk are about 381 revisions behind wtf time flies by

## Special thanks

- **Betonchero (My tester SGX544MP)**
- **ENO7Z (My tester GMA500)**
- **Simon Fenney (Imagination Technologies)**
- **Javi (Imagination Technologies)**

And everyone who has helped, tested or shown interest in this project. I really appreciate it!

If you own a GMA 500 and SGX544 device and want to help with testing, feel free to open an issue.

Made in Brazil 🇧🇷
( unfortunately ) 
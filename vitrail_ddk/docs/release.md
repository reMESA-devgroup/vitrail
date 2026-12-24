# Release readiness and publishing

## Engineering readiness checklist (R138 update)

- [x] Full source checkpoint verified, runtime preserved.
- [x] Default WebGL local pixels visible in physical window.
- [x] Tested native color/depth/stencil copy, scalar uniforms, R132/R133 scissor.
- [x] Exact tester kernel module compilation, matching vermagic and symbol CRCs.
- [ ] Usable WhatsApp, Discord, Telegram UI. No blank content.
- [ ] WebKit preserved framebuffer consumer fix, measured visible actual result.
- [ ] OpenArena/Minecraft genuine gameplay, performance and stability.
- [ ] Native Wayland and desktop paths, installation and rollback on supported actual kernels.
- [ ] 3D-only build/source extraction, complete attribution/provenance, known limitations and package.
- [ ] Review and explicit publication decision.

This handbook is an engineering reference, not an all-feature general beta. Kernel compatibility requires physical testing and installation evidence, not simply matching CRCs. Representative performance requires measured, reproducible workloads.

## Zensical: recommended documentation site

The editable source is Markdown, committed with code so reviews can track both. Zensical generates static pages with modern navigation, search and Mermaid diagrams; GitHub Pages can host the result. The web interface is maintained separately in the Nightly project. This branch contains the Markdown reference. Prepare workflow/Pages settings after reviewing the content; a public site may reveal material even if underlying source settings are private.

Preview in a project virtual environment (pin the version used for release):

```sh
python -m venv .venv
# Activate the environment for your OS
python -m pip install zensical
zensical serve
zensical build --clean
```

Alternatives: GitHub native Wiki is lightweight with a sidebar, but lives in a separate git repo; plain repository Markdown is the simplest review path; Docusaurus provides a larger JS ecosystem; Material for MkDocs is another static documentation framework. Zensical is the selected option for Vitrail. Site deployment is separate from the repository Markdown release.

### Official guides

- [Zensical getting started](https://zensical.org/docs/)
- [Zensical create site](https://zensical.org/docs/create-your-site/)
- [Zensical GitHub Pages deployment](https://zensical.org/docs/publish-your-site/)
- [Zensical navigation](https://zensical.org/docs/setup/navigation/)
- [Zensical diagrams](https://zensical.org/docs/authoring/diagrams/)
- [GitHub Wiki](https://docs.github.com/en/communities/documenting-your-project-with-wikis)
- [GitHub Pages source settings](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site)
- [Docusaurus deployment](https://docusaurus.io/docs/deployment)

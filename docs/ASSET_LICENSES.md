# Tetris 3D Rush asset and naming audit

This project currently uses four Content uassets reported by the repository audit: M_Block, M_Neon, M_Metal and M_BgTex. The runtime also uses UE engine default meshes/materials and procedural geometry. No external downloaded character, music or scene package was added in this phase. The existing binary assets need source/license verification before commercial redistribution; repository code MIT does not grant asset rights.

## Restrictions

- Do not import paid or scraped assets without owner approval and license evidence.
- Do not use the Tetris trademark as the final commercial product name without legal review. Candidate names are in docs/T6-Release-Gates.md and have not been searched or approved.
- The bevel preview is original generated geometry; it is disabled by default until PBR/material/visual review.
- Runtime background selection accepts local PNG/JPG/JPEG/BMP paths; this does not grant rights to images selected by users or ship them in the package.

## Original source candidate

SourceArt/generate_ceramic.py mathematically synthesizes128px Ceramic BaseColor/Normal/ORM maps without external samples; generated hashes/manifest in Saved/ArtCandidates/Ceramic-v1. No external author/URL/license is claimed; owner distribution terms remain to be decided. Three generator tests pass. Local candidate Content import produced V1 and corrected V2 ignored binaries; V2 strict graph audit passed. No PBR default material enable or visual acceptance; reproducible source retained. SourceArt/README.md documents channel and import requirements.

## Required before Release

Record source URL, author, license and redistribution terms for every material, texture, font, sound, particle and scene asset. Verify packaged cook dependencies and third-party notices. No commercial approval is implied by this ledger.

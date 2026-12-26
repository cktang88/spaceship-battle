# Reference media

Original files are for research. See [the direct download index](downloads.tsv) and [reading notes](Notebook.md) for provenance. The creative decisions, timing and fictional extrapolations are our own. No agency or studio endorses this production.

| Local file | Source and credit | What to look at |
|---|---|---|
| [saturn-shadow](plates/saturn-shadow.jpg) and [wide-eclipse](plates/wide-eclipse.jpg) | NASA, JPL, Caltech, Space Science Institute. Cassini image team | Faint rings and a very narrow edge on a largely unlit planet |
| [station](plates/station.jpg), [exploded station](plates/station-layout.png), [docking](plates/docking.jpg) | NASA. International Space Station | Repeating loads, hinge clearances and the difference between sunlit and shaded blankets |
| [voyager](plates/voyager-layout.jpg) | NASA, JPL. Voyager | Shadow-free fields of view and instrument separation |
| [lensing](plates/lensing.jpg), [light paths](plates/light-paths.jpg), [accretion](media/accretion.mp4) | NASA Goddard, Jeremy Schnittman. SVS 13326. Graphics by Francis Reddy | Front and back disk edges as inclination changes. The MP4 has a silent track |
| [annulus](plates/annulus.jpg), [orbit](media/orbit.mp4) | NASA, JPL, Caltech-IPAC. Robert Hurt. SVS 14619 | Occlusion, the near return and the background during a change in viewpoint |
| [ejecta](media/ejecta.mp4) | NASA, ESA, STScI, Jian-Yang Li (PSI). Video by Joseph DePasquale (STScI) | Early ejecta structure and later bending of the tail under solar radiation pressure |
| [Bennu surface](plates/Bennu_boulders.jpg) and [mosaic](plates/bennu-mosaic.jpg) | [NASA / Goddard / University of Arizona, OSIRIS-REx](https://science.nasa.gov/solar-system/asteroids/101955-bennu/) | PolyCam observed the 7.4 m boulder from about 5 km on 7 March 2019. Compare how dark contacts, exposed facets and the whole-body outline read at different distances. |
| [Didymos](plates/didymos-ridgeformation-picture1.png) | [Johns Hopkins APL / Olivier Barnouin, NASA DART](https://science.nasa.gov/missions/dart/nasas-dart-mission-sheds-new-light-on-target-binary-asteroid-system/) | Image, elevation and rotational disruption model. The model is an interpretation. |
| [albedo](plates/albedo.jpg) and [elevation](data/height.tif) | NASA, GSFC, ASU. LRO camera and LOLA teams. CGI Moon Kit, Ernie Wright, SVS 4720 | Separate a surface from its lighting. The floating-point DEM is in kilometers |
| [HYG 4.2](data/stars.csv.gz) | David Nash, [Astronexus](https://www.astronexus.com/hyg), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) | Hipparcos, Yale Bright Star and Gliese catalogue compilation |

The nearby-star selection, conversion to light-years, epoch offsets, regrouping and derived star tables are shared under the [same CC BY-SA 4.0 license](https://creativecommons.org/licenses/by-sa/4.0/). Polities, people, migration, the planet and the battle are invented. HYG is a historical catalogue with selection biases, unresolved systems and uncertain distances.

The films and games in the notebook are linked for study. Copies of their assets and soundtrack recordings are excluded. Science clips are retained in their original formats. The 3D animation uses newly built models and motion.

The [sky texture](data/starmap.exr) is [Deep Star Maps 2020, NASA SVS 4851](https://svs.gsfc.nasa.gov/4851/), visualization by Ernie Wright, Goddard Space Flight Center. The 8K galactic OpenEXR comes from Hipparcos-2, Tycho-2 and Gaia DR2 with supplementary catalogues. The movie uses this high-dynamic-range texture for distant stars. Nearby stellar parallax relative to Rán is not applied to this all-sky plate. The separately simulated settlement graph uses HYG positions.

### Surface engineering

Six [NASA technical records](Materials.md) give the material and protective-layout references. The publisher links, file names and original agency reports are kept together in the local archive.

### Restoring the local files

Run `python3 src/restore.py` with Python 3.11 or later from the project root to download the 38 original files from the [publishers](downloads.tsv). Use `--render` for just the star chart, Moon data and catalogue. Use `--check` for a local SHA-256 check against the [manifest](media.sha256). The script preserves changed files.

Stellar coordinates and derived tables in [the population simulation](../design/log/) carry the HYG 4.2 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) terms. David Nash compiled HYG at Astronexus. This project selects a local sample, assigns invented names and histories where applicable, models travel and projects the results for the Atlas.

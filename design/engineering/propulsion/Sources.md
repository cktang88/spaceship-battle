# Evidence behind the propulsion comparisons

Thirteen public NASA Technical Reports Server files are archived locally. The [download list](../../../research/downloads.tsv) points directly at each publisher PDF and the [SHA-256 ledger](../../../research/media.sha256) identifies each checked copy. From the project root run `python3 src/restore.py --check` to verify the archive or run it without the flag to fetch missing copies. The [other source register](../../../research/constraints/Index.md) covers current rocket, Hall, solar sail, structural and heat-transfer constraints. The papers below do not imply that planetary momentum exchange exists.

## P01

[Thomas, Gonzalez and Samuel, Development Status and Performance Metrics of the Advanced NEXT Ion Propulsion System](https://ntrs.nasa.gov/citations/20250008168), IEPC, 2025. Section on the thruster assembly, Table 3, Figure 11 and conclusion. The 36 cm active diameter is retained, with carbon optics examined to reduce erosion at increased current density. Throttle 2B gives 6 A beam current, 1,200 V, **330 mN**, 3,401 s, 67% and 40 mN/kW. Calculated thrust includes charge-state and divergence corrections. The paragraph above the table prints “330 N”. That conflicts with the table header, abstract, conclusion, 8.2 kW input and reported thrust per power. The latter gives 0.328 N. We use the tabulated millinewtons. The quoted 92–95% describes the power-processing unit (PPU), so using this for thruster efficiency would be a second error. Nothing here establishes flight life at the high-current end.

## P02

[Performance and High-Speed Characterization of a 100-kW Nested Hall Thruster](https://ntrs.nasa.gov/citations/20210013351), 2021. Abstract and high-power data. At 99 kW and 400 V the three-channel system reached 5.4 ± 0.1 N. Efficiency and specific impulse cover ranges across throttle settings. Combining the peaks from different settings would invent a superior test point. A simultaneous three-channel run did not exceed the sum of those channels individually. This constrains claims about putting more rings in one opening.

## P03

[Thrust Vectoring Systems](https://ntrs.nasa.gov/citations/19730009089), 1972. Summary and conclusions. A 5 cm electrostatic and a 30 cm mechanical system each exceeded 10° deflection in arbitrary azimuth. The larger device took about a minute to respond. This motivates a 10° first comparison, followed by an unrestricted sweep. It establishes neither an upper bound on future steering nor a working design for teranewton thrust.

## P04

[NEXT Ion Thruster Performance Dispersion Analyses](https://ntrs.nasa.gov/citations/20080012741), 2008. Summary and component evaluation. Unit-to-unit and operating-point spread in beam currents, impingement, coupling and discharge performance matter before relying on redundant channels. The fictional 90% area fraction is an illustrative allowance and is not derived from this work.

## P05

[Status of NASA’s Evolutionary Xenon Thruster Long-Duration Test as of 50,000 h and 900 kg Throughput](https://ntrs.nasa.gov/citations/20140012483), 2013. Test history and wear observations. Time in operation and mass processed are separate limits. A high specific impulse demonstration without an erosion history under the proposed flight duty cannot select a maintenance interval.

## P06

[Post-Test Inspection of NEXT Long Duration Test Hardware, Ion Optics](https://ntrs.nasa.gov/citations/20170002704), 2016. Abstract and inspection photographs. The test processed about 918 kg of xenon and delivered 35.5 MN s of impulse over more than 51,000 hours. It informs the use of protected, serviceable optics and replaceable high-flux inserts. It does not imply a 51,000-hour lifetime for a different grid material.

## P07

[Integrity of the Plasma Magnetic Nozzle](https://ntrs.nasa.gov/citations/20100000017), 2009. Abstract and model of a plasma-field interface. An invisible magnetic boundary can have finite length, currents and a constrained transition region. Magnetically directing a jet leaves pressure and support loads. A nozzle-free appearance cannot by itself establish that an interior is empty.

## P08

[Computational Studies of Magnetic Nozzle Performance](https://ntrs.nasa.gov/citations/20140002458), 2013. Numerical model and comparison with experiment. Expansion, detachment and the fraction of jet energy in the useful direction matter. The ideal collimated comparison omits those losses and sets a deliberately favorable baseline.

## P09

[Advanced Concepts, Aneutronic Fusion Power and Propulsion](https://ntrs.nasa.gov/citations/20120003723), 2012. Concept presentation. Directing charged products into exhaust or converting part of their energy into electricity gives competing system layouts. The example speed of 1,000 km/s and conversion fraction in the film study are independent assumptions. No demonstrated fusion rocket is claimed.

## P10

[Continued Development of the Pulsed Magnetic Nozzle for the Pulsed Fission Fusion Vehicle](https://ntrs.nasa.gov/citations/20210017608), 2021. Nozzle concept and risk-reduction tests. A pulsed device has a repetition, chamber and stress problem even if the time-averaged impulse looks attractive. A design study of the magnetic interface cannot validate the underlying power source.

## P11

[Nuclear Thermal Rocket and Vehicle Characteristics and Sensitivity Trades for NASA’s Mars Design Reference Architecture 5.0](https://ntrs.nasa.gov/citations/20120012928), 2009. Abstract and mission design cases. The 900–910 s specific impulse range is a mission-trade assumption. The 910 s comparison uses the favorable end solely for equivalent exhaust speed. Real tank, shield and stage mass can be substantial.

## P12

[Beamed-Energy Propulsion Study](https://ntrs.nasa.gov/citations/20120002761), 2012. Summary and comparison of architectures. A beamed vehicle can move some equipment offboard. The transmitting array, power, geometry and beam capture then become part of the transport system. The film’s perfect mirror row is a separate physical bound.

## P13

[Beamed-Energy Propulsion, Considerations for Beaming High Energy-Density Electromagnetic Waves](https://ntrs.nasa.gov/citations/20150010986), 2015. Analysis of beam propagation at 1.06 micrometres and 2.0 millimetres. Beam size and diffraction invalidate the assumption that every photon from an arbitrarily distant source reaches a small moving target. The mirror calculation grants every incident photon to the vehicle and charges no source losses.

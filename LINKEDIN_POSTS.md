# CrucibleFEA 3D Case Studies: LinkedIn Post Series

This document contains 11 ready-to-publish LinkedIn posts covering every 3D engineering simulation in CrucibleFEA. Each post is written in plain English so anyone without a mechanical or aerospace background can follow along, and each includes a media checklist specifying the real-life photo, simulation plot, and Three.js player GIF/video movement types to attach.

## Series Roadmap

* **Post 1 (Space / Series Launch)**: Hypersonic Titanium Grid Fin (`grid_fin`)
* **Post 2 (Space / Propulsion)**: Actively Cooled Rocket Thrust Chamber (`regen_chamber`)
* **Post 3 (Space / Propulsion)**: Rocket Chamber Wall under Extreme Heat and Pressure (`nozzle_thermoelastic`)
* **Post 4 (Space / Satellites & Optics)**: Space Telescope Bipod Mount (`bipod_flexure`)
* **Post 5 (Space / Satellites)**: CubeSat Spacecraft Vacuum Cooler (`cubesat_radiator`)
* **Post 6 (Space / Planetary Robotics)**: Mars Rover Titanium Flex Wheel (`rover_wheel`)
* **Post 7 (Aerospace / Airframes)**: Aircraft Attachment Bracket (`lug_bracket`)
* **Post 8 (Robotics)**: Humanoid Robot Joint Housing (`actuator_housing`)
* **Post 9 (Robotics)**: Monolithic Compliant Robot Gripper (`compliant_gripper`)
* **Post 10 (Automotive / Motorsport)**: Supercar Vented Brake Rotor (`brake_rotor`)
* **Post 11 (Automotive / Motorsport)**: Motorsport Suspension Upright (`suspension_upright`)

***

## Post 1: Hypersonic Titanium Grid Fin (Series Launch)

### Media Checklist
* **Real-life photo**: A close-up photo of a titanium grid fin mounted on a reusable rocket booster (such as a SpaceX Falcon 9 first stage) glowing or covered in soot after reentry.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/grid-fin`) showing the **Temperature** heatmap (glowing red/orange 898 K / 625 C leading edges vs. cool blue 320 K / 47 C drive shaft) and/or **Von Mises Stress** map.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Reentry Aero-Heating bend**: Press Play in the Three.js viewer to record the fin flexing under supersonic air drag and heat.
  2. **Mode 1 (198 Hz)**: First flap bending movement (the whole waffle frame swaying back and forth).
  3. **Mode 2 (236 Hz)**: Twisting / torsion movement around the drive shaft.
  4. **Mode 3 (505 Hz)**: Higher-order edgewise / saddle flexing.
  5. **Mode 4 (651 Hz)**: Complex local lattice flexing across the waffle cells.

### LinkedIn Post Copy

I recently revived one of my older custom C++ physics simulation projects (CrucibleFEA) with the help of Gemini Neon, and I have been putting it to work testing iconic hardware across aerospace, robotics, and motorsport.

To kick off the series, let's start in space with one of the coolest pieces of hardware flying today: a **hypersonic titanium grid fin**.

If you have ever watched a reusable rocket booster fall back to Earth and land itself, you have seen these waffle-shaped metal paddles at the top of the rocket. At four times the speed of sound (Mach 4), air friction turns the front edges of that waffle glowing hot while huge aerodynamic drag tries to snap it right off the booster.

Using CrucibleFEA, I split a 3D titanium grid fin into 30,239 connected points and 90,717 math unknowns to simulate what happens during reentry:

* **Extreme heat**: The leading edges hit **625 C (1,156 F)** from supersonic air friction, while the bolted drive shaft stays cool at **47 C (117 F)**.
* **Bending and strength**: Under 85 kPa of leading-edge air pressure and 18 kPa of drag inside the waffle cells, the tip bends by **2.64 mm**. Peak internal force (stress) reaches **182.1 MPa**, giving it a **4.83x safety cushion** before Grade 5 titanium permanently bends.
* **Vibration safety**: Just like a guitar string or a tuning fork, every structure has natural frequencies where it loves to shake. If air turbulence hits those exact speeds, the fin can tear itself apart (a dangerous effect called flutter). The 3D vibration check found the fin's lowest natural shaking modes at **198 Hz** (flapping), **236 Hz** (twisting), **505 Hz**, and **651 Hz**, meaning the waffle grid is stiff enough to resist aerodynamic flutter.

I attached a real-life photo of a booster grid fin, the temperature simulation plot, and a GIF of the interactive Three.js viewer animating the reentry bend plus all four 3D vibration modes!

I will be sharing more posts over the next couple of weeks analyzing real-world rocket engines, space telescopes, Mars rover wheels, humanoid robot joints, and supercar brakes. Stay tuned!

#AerospaceEngineering #SpaceTech #Simulation #FEA #Cpp #Robotics #Engineering

***

## Post 2: Actively Cooled Rocket Thrust Chamber

### Media Checklist
* **Real-life photo**: Cutaway or close-up of a regeneratively cooled rocket engine combustion chamber showing the internal copper cooling channels (e.g., SpaceX Raptor, RS-25, or NASA milled-channel chamber).
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/regen-chamber`) showing the **Temperature** cross-section (blue 120 K / -153 C freezing fuel channels pulling heat out of the 752 K / 478 C hot copper wall).
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Thermoelastic expansion cycle**: Press Play in the Three.js viewer to animate the quarter-section wall expanding outward and bulging slightly under 10 MPa combustion pressure + 15 MPa coolant pressure, switching between **Temperature**, **Von Mises Stress**, and **Displacement** views.

### LinkedIn Post Copy

Part 2 of reviving my custom 3D physics simulator (CrucibleFEA) with Gemini Neon: **how do rocket engines keep from melting when the fire inside is hotter than lava?**

Inside a rocket thrust chamber, burning propellant hits **2,600 K (2,327 C)**, far above the melting point of steel or copper. No single metal can survive that heat while holding back massive pressure.

The real-world trick is using two bonded metals: a **copper alloy inner wall** (which pulls heat away fast) wrapped in a **nickel superalloy outer shell** (which acts like a high-strength belt). Engineers machine tiny channels inside the copper and pump **freezing liquid fuel at -153 C (120 K)** through them before it ever reaches the burner.

I simulated a 90-degree slice of this two-metal wall with six cooling channels (30,906 math unknowns) in CrucibleFEA:

* **100% heat capture**: **36,122 watts** of heat pour into the inner wall from the rocket fire, and the freezing fuel channels carry away **100%** of it (0.00% energy balance error). That keeps the copper at **478 C**, safely below its softening point, and the outer nickel shell at **248 C**.
* **Why rocket chambers age**: Because the hot inner copper tries to expand while the cold fuel and strong outer jacket hold it back, simple elastic math predicts **849 MPa** of squeeze in the thin copper ribs (more than copper's 340 MPa bending limit). Using a realistic permanent-bend (plasticity) solver shows the copper yields just slightly (**2.05%** strain), relaxing the stress to **351.5 MPa** and giving an estimated life of roughly **306 rocket firings**, while the outer nickel jacket stays completely solid with a **1.27x safety cushion**.

In the GIF below, you can see the interactive 3D viewer animating how the wall swells and stretches under combined fire, freezing fuel, and pressure.

Next up: what happens to a rocket wall *without* active cooling channels, and how we double-check the math against classic textbook formulas.

#RocketScience #Aerospace #ThermalEngineering #Simulation #FEA #Propulsion

***

## Post 3: Rocket Chamber Wall under Extreme Heat and Pressure

### Media Checklist
* **Real-life photo**: Glowing hot rocket engine nozzle bell or chamber test firing on a stand (e.g., radiative-cooled or uncooled test section).
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/nozzle-thermoelastic`) showing the **Temperature** gradient through the cylinder wall (900 K inside to 350 K outside) and/or the **Z-clip cross-section** in **Von Mises Stress** mode.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Thermal + pressure expansion cycle**: Press Play in the Three.js viewer to animate the cylinder wall expanding radially under 200 atmospheres of internal pressure + 550 C through-wall temperature jump, while dragging the Z-clip / section view and toggling between **Temperature** and **Stress**.

### LinkedIn Post Copy

Part 3 of my CrucibleFEA simulation series with Gemini Neon: **why a "simple" rocket wall is actually a brutal tug-of-war between heat and pressure.**

Think about running hot water over a stuck metal jar lid: metal expands when it heats up. Now imagine a thick superalloy rocket wall (Inconel 718) where the inside is **627 C (900 K)**, the outside is **77 C (350 K)**, and combustion gas pushes outward at **200 atmospheres of pressure**.

The hot inner layer desperately wants to expand, but the cooler outer layer holds it back like a tight ring. That traps the inner wall in an intense squeeze while stretching the outer wall.

Before trusting a custom simulator on complex aerospace parts, you have to prove its math matches exact textbook physics:

* **Heat accuracy**: CrucibleFEA's 3D temperature curve through the wall matched the exact textbook equation within **0.037%**.
* **Stress accuracy**: Combining heat expansion and 200 atmospheres of pressure, the 3D hoop stress matched classic mechanical engineering formulas within **0.58%**.
* **Real-life takeaway**: Peak combined stress at the hot inner surface hits **1,389.5 MPa**, which explains why uncooled rocket walls crack fast and why engineers have to add the freezing fuel channels we looked at in Post 2!

Check out the real-life glowing rocket test, the heat map, and the 3D viewer GIF showing the wall breathing outward under heat and pressure.

Next up: moving from fiery rocket engines to ultra-precise **space telescope camera mounts**.

#SpaceEngineering #RocketEngines #PhysicsSimulation #FEA #Validation #Aerospace

***

## Post 4: Space Telescope Bipod Mount

### Media Checklist
* **Real-life photo**: Close-up of a space telescope or satellite optical bench showing titanium bipod flexure mounts (e.g., JWST, Hubble, or commercial star tracker flexure brackets).
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/bipod-flexure`) showing **Von Mises Stress** on the three-legged titanium mount during the +60 K orbital warm-up or 15g launch load.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Launch Stress (15g)**: Press Play to show the tiny, ultra-stiff vertical/lateral deflection during rocket liftoff.
  2. **Mode 1 (1,004 Hz)**: First sideways swaying mode of the camera ring.
  3. **Mode 2 (1,004 Hz)**: Perpendicular sideways swaying mode (symmetric pair).
  4. **Mode 3 (1,887 Hz)**: Twisting / axial bounce mode.
  5. **Mode 4 (2,278 Hz)**: Higher-order S-curve flexing of the thin titanium blades.

### LinkedIn Post Copy

Part 4 of my CrucibleFEA series with Gemini Neon: **how do you bolt a sensitive telescope camera onto a rocket so it survives a violent launch, yet does not warp when the sun heats up the spacecraft?**

A spacecraft camera mount faces two opposite jobs:
1. During launch, it has to hold a 2.5 kg camera rock-steady under **15g of acceleration** (15 times Earth's gravity) and deafening rocket vibrations.
2. Once in orbit, sunlight warms the aluminum spacecraft frame by **+60 C**, causing the frame to expand. If the camera mount were completely rigid, that expanding frame would twist the camera and blur its aim.

The engineering solution is a **three-legged titanium bipod flexure**. Its thin machined blades act like precision springs: stiff enough to survive launch, but flexible enough to bend sideways when the spacecraft warms up without tilting the camera lens.

Simulating 69,330 math unknowns in CrucibleFEA showed:

* **Launch survival**: Under 15g launch loads, stress peaks at just **12.4 MPa**, a massive **70.7x safety cushion** below titanium's limit.
* **Vibration safety**: Rocket providers require mounts to vibrate faster than 100 Hz so engine rumble cannot trigger resonance. This mount's lowest natural frequencies are **1,004 Hz** (more than 10x stiffer than required).
* **Pinpoint aim in orbit**: When the aluminum spacecraft expands by +60 K, the titanium blades flex safely at **194.8 MPa** (4.5x safety cushion) and keep the camera's aiming tilt down to **0.12 microradians** (about **0.000007 degrees**!).

In the GIF, you can see the 15g launch load plus all four 3D vibration shapes animated in Three.js.

Next up: how satellites stay cool in the airless vacuum of space.

#SpaceTelescope #SatelliteDesign #Optomechanics #Titanium #FEA #Aerospace

***

## Post 5: CubeSat Spacecraft Vacuum Cooler

### Media Checklist
* **Real-life photo**: A CubeSat or small satellite exterior showing a metallic radiator panel or internal copper/aluminum thermal strap assembly.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/cubesat-radiator`) showing the **Temperature** map (how evenly the recessed copper plate spreads heat across the aluminum panel) and the **Von Mises Stress** map around the four corner bolt holes.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Thermal expansion distortion cycle**: Press Play in the Three.js viewer to animate how the warmer panel bows and pushes against its four corner bolts, toggling between **Temperature** and **Von Mises Stress**.

### LinkedIn Post Copy

Part 5 of my CrucibleFEA series with Gemini Neon: **how do you cool a computer in space when there is no air for a fan?**

On Earth, your laptop pushes hot air away with a fan. In the vacuum of space, fans do nothing because there is no air. A small satellite (CubeSat) still packs radios, flight computers, and spinning reaction wheels that pump out heat. Without cooling, the chips would cook themselves.

The solution is a **two-metal radiator panel**: electronics sit on a **copper plate** (which spreads heat out fast so there are no hotspots) recessed into a ribbed **aluminum panel** that glows the heat away as invisible infrared light into **-269 C (4 K) deep space**.

Using CrucibleFEA's nonlinear space-radiation solver (73,923 math unknowns), I simulated **19 watts** of onboard electronics heat:

* **Even cooling without air**: The solver balanced incoming chip heat and outgoing infrared radiation to **0.00% error** in just 4 steps. All three chip pads stayed cool and nearly identical in temperature (**40.4 C to 41.1 C**), well below the 85 C electronics danger zone.
* **Orbit day-and-night swing**: Tracking a full 90-minute Low Earth Orbit (55 minutes in sunlight, 35 minutes in Earth's shadow), the panel smoothly cycles between **40.8 C** and **8.5 C**.
* **Two-metal tug-of-war**: Because aluminum expands faster than copper when warm and four corner bolts hold the panel down, internal stress hits **196.5 MPa** in the aluminum (**1.40x safety cushion**) and **66.7 MPa** in the copper (**3.30x safety cushion**).

Take a look at the 3D heat-spread map and the animated Three.js distortion clip below.

Next up: rolling across the rocky surface of Mars without rubber tires!

#CubeSat #SmallSat #SpacecraftDesign #ThermalControl #FEA #SpaceTech

***

## Post 6: Mars Rover Titanium Flex Wheel

### Media Checklist
* **Real-life photo**: A Mars rover wheel (such as Perseverance, Curiosity, or NASA Glenn's shape-memory / spring tire) driving over sharp Martian rocks.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/rover-wheel`) showing **Von Mises Stress** concentrated cleanly in the six curved C-spring spokes under a rock impact.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Rock Impact Stress**: Press Play in the Three.js viewer to animate the bottom tread flexing inward and sideways like a shock absorber.
  2. **Mode 1 (205 Hz)**: Hub-to-rim axial drum bounce.
  3. **Mode 2 (402 Hz)**: First radial 6-spoke squashing/ovalizing vibration.
  4. **Mode 3 (402 Hz)**: Perpendicular radial squashing mode (symmetric pair).
  5. **Mode 4 (482 Hz)**: Higher-order rim wave vibration.

### LinkedIn Post Copy

Part 6 of my CrucibleFEA series with Gemini Neon: **why Mars rovers do not use rubber tires.**

On Mars, temperatures swing by 100 C every day, UV radiation ruins rubber, and razor-sharp volcanic rocks can shred thin metal drums. Instead of air-filled tires, planetary rovers can use **titanium wheels with curved C-shaped spokes** that act like built-in shock absorbers.

I modeled a 320 mm titanium rover wheel with 12 traction cleats and 6 spring spokes (76,455 math unknowns) in CrucibleFEA and slammed the bottom tread with a **2,500 N upward rock impact** plus **600 N of sideways slope force**:

* **Built-in suspension**: The bottom rim flexes inward by **0.22 mm**, behaving like a calibrated spring with a stiffness of **11,488 N/mm**.
* **Built to survive**: Peak stress in the curved titanium spokes reaches just **75.6 MPa**, giving an **11.6x safety cushion** against permanent bending.
* **Vibration modes**: The 3D modal solver mapped the wheel's natural shaking patterns at **205 Hz** (axial drum bounce), **402 Hz** (symmetric radial squashing pair), and **482 Hz**.

Watch the GIF of the Three.js player to see the wheel cushion a rock impact and cycle through all four 3D vibration shapes!

Next up: our last aerospace stop before diving into robotics and motorsport: an **aircraft wing attachment bracket**.

#MarsRover #PlanetaryRobotics #SpaceExploration #Titanium #FEA #Engineering

***

## Post 7: Aircraft Attachment Bracket

### Media Checklist
* **Real-life photo**: A close-up of an aircraft clevis lug or wing/landing-gear pin-joint bracket bolted to an airframe.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/lug-bracket`) showing **Von Mises Stress** with twin symmetrical red hotspots on the left and right edges of the circular pin hole.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **1.5-ton upward pull cycle**: Press Play in the Three.js viewer to animate the bracket stretching upward around the steel pin, switching between **Von Mises Stress** and **Displacement**.

### LinkedIn Post Copy

Part 7 of my CrucibleFEA series with Gemini Neon: **why a tiny hole in an airplane bracket concentrates force like a tear in a piece of paper.**

Attachment lugs are the metal "ears" on aircraft wings, landing gear, and spacecraft frames that link heavy beams together with a steel pin. If you have ever noticed how easily a sheet of paper rips once you cut a small notch in it, metal behaves the exact same way: force has to detour around a circular pin hole, piling up on the thin side walls.

I tested a 7075-T6 aerospace aluminum bracket in CrucibleFEA by bolting the flat base and pulling upward on the pin hole with **15,000 N** (about **3,370 lbs**, roughly the weight of a compact car):

* **Pin pressure realism**: Instead of pulling on a single fake point, the solver spreads a smooth cosine-shaped pressure across the upper half of the hole, just like a real steel pin pressing against aluminum.
* **The stress pile-up**: Peak stress hits **85.7 MPa** symmetrically on the left and right edges of the hole, which is **2.38x higher** than the average stress across the metal (matching classic aerospace design handbooks).
* **Safety cushion**: Even under a 1.5-ton pull, the bracket stretches only **0.049 mm** and maintains a **5.87x safety cushion** below aluminum's permanent bending limit (503 MPa).

Check out the stress hotspots and animated pull cycle in the Three.js GIF below.

Next up: shifting gears into **humanoid robotics**!

#Aerospace #AircraftDesign #MechanicalEngineering #StructuralAnalysis #FEA

***

## Post 8: Humanoid Robot Joint Housing

### Media Checklist
* **Real-life photo**: Exposed hip or knee quasi-direct-drive actuator module on a modern humanoid or quadruped robot (showing the machined aluminum housing and cooling fins).
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/actuator-housing`) showing **Von Mises Stress** around the weight-saving cutouts and **Temperature** across the 12 outer cooling fins.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Combined heat + impact + torque deformation**: Press Play in the Three.js viewer to animate the housing twisting and flexing under landing shock and motor torque, switching between **Von Mises Stress**, **Displacement**, and **Temperature**.

### LinkedIn Post Copy

Part 8 of my CrucibleFEA series with Gemini Neon: **what happens inside a humanoid robot's hip joint when it lands from a jump.**

Modern humanoid and quadruped robots pack a high-power electric motor, gearbox, and precision bearing into every hip and knee. To keep the robot agile, engineers carve away as much aluminum as possible. That creates two risks:
1. Waste heat from the motor can weaken the internal magnets (which start losing strength above 105 C).
2. A hard landing can squeeze the circular bearing seat into an oval, causing the joint to grind or lock up.

I simulated a lightweight 7075-T6 aluminum joint housing with **12 outer cooling fins** and **6 weight-saving cutouts** (102,594 math unknowns) under **85 W of continuous motor heat**, a **1,000-lb (4.5 kN) landing shock**, and **120 N m of twisting torque**:

* **Cooling fins work**: The outer fins keep the entire housing between **78.4 C and 80.9 C**, giving comfortable headroom below the 105 C magnet limit.
* **Strength under shock**: Peak stress reaches **209.9 MPa** near the cutouts, holding a **2.40x safety cushion**.
* **Bearing roundness**: Under full landing impact, the 52 mm circular bearing seat goes out-of-round by **108 micrometers (0.11 mm)**, about the thickness of a single sheet of paper, giving engineers an exact number to size bearing clearances.

Watch the Three.js GIF to see the joint twist and flex under combined heat, torque, and impact!

Next up: a **zero-gear, single-piece titanium robot gripper** that bends like a living hinge.

#HumanoidRobots #Robotics #Actuators #Mechatronics #FEA #Engineering

***

## Post 9: Monolithic Compliant Robot Gripper

### Media Checklist
* **Real-life photo**: A 3D-printed or wire-EDM machined monolithic compliant gripper or flexure mechanism pinching an object with zero pins or gears.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/compliant-gripper`) showing **Von Mises Stress** glowing cleanly inside the thin living-hinge blades while the rigid jaws remain low-stress blue.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **7.5x jaw pinch animation**: Press Play in the Three.js viewer to watch the tiny backward pull on the center tab swing both rigid jaws inward to pinch shut.

### LinkedIn Post Copy

Part 9 of my CrucibleFEA series with Gemini Neon: **a robot hand with zero gears, zero bearings, and zero screws.**

Traditional robot grippers use pins and gears that wear out, rattle, and trap dust. A **compliant mechanism** replaces every moving joint with thin, precision-machined metal blades (living hinges) that bend elastically like springs. Because the entire gripper is carved from one solid piece of titanium, it has zero looseness and never needs oil.

I simulated a single-piece Ti-6Al-4V titanium gripper (51,609 math unknowns) in CrucibleFEA by bolting the back frame and pulling the central actuator pin with **1,200 N**:

* **7.55x motion multiplier**: Pulling the center tab backward by just **0.42 mm** swings the jaw tips inward by **3.17 mm**, amplifying the stroke more than seven-and-a-half times!
* **Built for millions of cycles**: Stress concentrates cleanly inside the 2.8 mm living hinges at **234.9 MPa**, giving a **3.75x cushion** before permanent bending and a **1.92x cushion** below titanium's infinite-life fatigue limit (meaning it can open and close millions of times without cracking).

The Three.js GIF below makes it super clear how a tiny pull turns into a wide pinch!

Next up: shifting into **supercar and F1 motorsport**, starting with a **glowing vented brake rotor**.

#Robotics #CompliantMechanisms #MechanicalDesign #Titanium #FEA

***

## Post 10: Supercar Vented Brake Rotor

### Media Checklist
* **Real-life photo**: A race car or supercar brake disc glowing cherry-red under heavy braking at night.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/brake-rotor`) showing the **Temperature** contrast (hot 223 C friction track vs. cool 27 C center wheel hub) and the 3-second temperature curve.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Thermal shock + spin + caliper drag**: Press Play in the Three.js viewer to animate the rotor expanding outward under 260 kW of braking heat, 2,580 RPM centrifugal spin, and brake-pad drag, toggling between **Temperature** and **Von Mises Stress**.

### LinkedIn Post Copy

Part 10 of my CrucibleFEA series with Gemini Neon: **what happens inside a supercar brake disc during a 3-second emergency stop from 200 mph.**

When a race car slams on the brakes, a single front brake disc absorbs hundreds of kilowatts of energy in seconds. The outer rubbing ring heats up almost instantly while the central hub bolted to the wheel stays cool. Because hot metal tries to expand against a cool center, huge internal stresses form around the cooling holes and internal air vanes, on top of centrifugal force pulling the disc outward at **2,580 RPM**.

I ran a 3.0-second time-stepping simulation (160,704 math unknowns, the largest mesh in this series!) on a cast-iron rotor with 12 internal cooling vanes and 12 cross-drilled holes:

* **Instant heat spike**: In just 3 seconds at **260 kW** braking power, the friction track jumps from **27 C to 223.4 C**, while the recessed wheel hub stays at **26.9 C** (protecting the wheel bearings from cooking).
* **Pushed to the limit**: Combined heat shock, spin, and 7.5 kN of brake-pad drag distort the rotor by **0.43 mm** and push peak stress to **299.8 MPa**, leaving a razor-thin **1.07x safety cushion** below cast-iron's 320 MPa limit. That is why racing brakes live right on the edge of thermal cracking!

Check out the thermal contrast and animated 3D distortion in the Three.js GIF below.

Next up (and our final post in the series!): the **motorsport suspension upright** that connects the wheel, tire, and brakes to the race car!

#Motorsport #AutomotiveEngineering #Brakes #F1 #Simulation #FEA

***

## Post 11: Motorsport Suspension Upright (Series Finale)

### Media Checklist
* **Real-life photo**: CNC-machined billet aluminum race car suspension upright (wheel hub knuckle) mounted inside a wheel assembly with wishbones and brake caliper.
* **FEA simulation plot**: Screenshot from CrucibleFEA (`/suspension-upright`) showing **Von Mises Stress** around the weight-relief pockets, steering arm, and caliper ears.
* **GIF / Video of Three.js player mode (all movement types)**:
  1. **Combined 3g bump + cornering + braking**: Press Play in the Three.js viewer to animate the knuckle flexing under simultaneous multi-axis track loads, toggling between **Von Mises Stress** and **Displacement**.

### LinkedIn Post Copy

Part 11 (and the finale!) of my CrucibleFEA series with Gemini Neon: **the single sculpted aluminum part that takes every bump, corner, and braking slam on a race car.**

The suspension upright (or steering knuckle) is the hub where everything meets: the spinning wheel bearing, the brake caliper, the steering arm, and the upper and lower suspension arms. Motorsport teams CNC-machine away extra metal using weight-relief pockets to keep the wheels light and responsive, without letting the wheel bearing twist out of shape.

In CrucibleFEA, I tested a machined 7075-T6 aluminum upright (80,043 math unknowns) under **simultaneous** track abuse:
* **8.5 kN (3g)** vertical bump impact
* **4.2 kN (1.5g)** sideways cornering force
* **4.2 kN (1.5g)** braking force + **3.6 kN** brake caliper reaction

The results:
* **Stiff and strong**: Maximum deflection stays at just **0.30 mm** and peak stress hits **91.8 MPa**, giving a solid **5.48x safety cushion** below permanent bending.
* **Smooth wheel bearing**: Under full cornering and braking at the same time, the 60 mm wheel-bearing bore stays circular within **53 micrometers (0.053 mm)**, about half the width of a human hair!

Reviving this custom C++ FEA solver with Gemini Neon and running it across 11 real-world components (from hypersonic titanium grid fins and rocket chambers to Mars rover wheels, humanoid robot joints, and supercar brakes) has been a blast.

I will be sharing more deep-dives and new component simulations soon. **Which real-world part should I simulate next?** Drop your ideas in the comments!

#Motorsport #RaceCarEngineering #CNC #MechanicalEngineering #FEA #Simulation

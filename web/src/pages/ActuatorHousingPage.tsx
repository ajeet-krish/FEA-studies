import React from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  MarginNote,
  MonographChapter,
  ReportSection,
  StaticFigure,
  StudyMetadataStrip,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const ActuatorHousingPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.actuator_housing;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '102,594';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '34,198';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '18,132';
  const tMin = meta?.T_min_c ? `${Number(meta.T_min_c).toFixed(1)} C` : '78.4 C';
  const tMax = meta?.T_max_c ? `${Number(meta.T_max_c).toFixed(1)} C` : '80.9 C';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '209.9 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(2) : '2.40';
  const ovalUm = meta?.bearing_ovalization_um ? `${Number(meta.bearing_ovalization_um).toFixed(1)} um` : '108.0 um';

  return (
    <MonographChapter
      chapterLabel="Chapter 05 · Case Study 5"
      title="Humanoid Robot Joint Housing"
      lead="Can a lightweight aluminum robot hip or knee housing handle 85 W of continuous motor heat, a 1,000-lb landing shock, and 120 N m of twisting torque without overheating or squeezing its bearing out of round?"
    >
      <StudyMetadataStrip
        cadFile="actuator_housing.step"
        driverFile="main_actuator_housing.cpp"
        meshSummary="3D T10 Al 7075-T6"
        solverSummary="3D Thermal + Coupled Stress"
      />
      <ReportSection number="5.1" title="Why Robot Joints Are Hard to Design">
        <MarginNote label="Bearing Fit">
          85 W motor heat + 4.5 kN landing shock + 120 N m torque; bore ovality stays within precision bearing clearance.
        </MarginNote>
        <p>
          Modern humanoid and quadruped robots pack a high-power electric motor, gearbox, and precision bearing into
          every hip and knee joint. Because robots must stay light, engineers machine away as much metal as possible.
          That creates two risks: the motor can overheat and weaken its magnets, or a hard landing can squeeze the
          circular bearing seat into an oval, causing the joint to bind.
        </p>
        <p>
          This 3D model (<code className="text-xs">actuator_housing.geo</code>) includes 12 outer cooling fins, six
          weight-saving cutouts, a rear bolt flange, and a front bearing seat, discretized into {nodes} nodes and{' '}
          {elems} curved blocks ({dofs} unknowns).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="actuator_housing.json"
          figureNumber="Figure 5.1"
          caption="Interactive 3D robot joint housing under motor heat, landing shock, and twisting torque. Switch fields to view Stress, Displacement, or Temperature."
          defaultField="von_mises"
          defaultColormap="turbo"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="5.2" title="Measuring Heat, Torque & Bearing Roundness">
        <p>
          First, CrucibleFEA simulates 85 W of waste heat from the electric motor escaping through the 12 outer cooling
          fins and into the robot leg frame. Next, it combines that thermal expansion with a 4.5 kN (about 1,000 lbs)
          radial shock load on the bearing seat and 120 N m of twisting motor torque, then measures how much the
          circular bearing seat stretches out of round:
        </p>
        <MathBlock
          tex={String.raw`\tau_\theta = \frac{T_{\text{peak}}}{r_s A_s}, \qquad \Delta D_{\text{oval}} = 2\left(\max_{\Gamma_b} u_r - \min_{\Gamma_b} u_r\right), \qquad u_r = \frac{u_x x + u_y y}{r}`}
          eqNumber="5.1"
          caption="Motor torque shear load and peak-to-valley bearing seat ovalization (out-of-roundness)."
        />
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 5.1"
        caption="7075-T6 aluminum properties and combined robot operating loads."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Housing Alloy', val: 'Aluminum 7075-T6 (Strength limit = 503 MPa)' },
          { param: 'Motor Waste Heat', val: '85.0 W continuous heat on inner stator wall' },
          { param: 'Landing Impact Load', val: '4.5 kN (about 1,000 lbs) radial bearing force' },
          { param: 'Peak Twisting Torque', val: '120.0 N m reaction torque on stator wall' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="5.3" title="Thermal Headroom, Strength & Bearing Fit">
        <p>
          With 12 outer cooling fins, the housing stays between <strong>{tMin}</strong> and <strong>{tMax}</strong>,
          giving plenty of margin below the 105 C limit where motor magnets start losing strength. Peak structural stress
          reaches <strong>{maxVm}</strong> near the weight-saving cutouts, maintaining a{' '}
          <strong>{fos}x safety margin</strong>.
        </p>
        <p>
          Under the full 4.5 kN impact shock, the 52 mm bearing seat goes out-of-round by <strong>{ovalUm}</strong>{' '}
          (roughly the width of a human hair), giving engineers a concrete number to check bearing clearance.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 5.2"
        caption="Summary of robot joint temperature, safety margin, and bearing roundness."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Operating Temperature', value: `${tMin} to ${tMax}`, notes: 'Safely below the 105 C magnet-damage limit' },
          { metric: 'Peak Combined Stress', value: maxVm, notes: 'Heat + impact shock + twisting torque combined' },
          { metric: 'Safety Margin (Factor of Safety)', value: `${fos}x`, notes: `Can carry ${fos}x this shock before permanent bending` },
          { metric: 'Bearing Seat Out-of-Roundness', value: ovalUm, notes: 'Total diameter distortion under 4.5 kN shock' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/actuator_contour_fields.png"
          alt="3D isometric temperature and combined Von Mises stress contours on the robot joint housing"
          figureNumber="Figure 5.2"
          caption="3D isometric contours of stator and cooling-fin temperature (78.4 C to 80.9 C) and combined shock plus torque stress (209.9 MPa peak)."
        />
        <StaticFigure
          src="./assets/images/pub/actuator_cross_section.png"
          alt="Actuator housing cross-section temperature and Von Mises stress"
          figureNumber="Figure 5.3"
          caption="Mid-plane thermal map (78.4 C to 80.9 C) and combined shock plus torque stress distribution (FoS = 2.40x)."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/actuator_bore_ovalization.png"
            alt="Polar bearing bore radial ovalization profile"
            figureNumber="Figure 5.4"
            caption="Exaggerated polar out-of-roundness profile of the 52 mm bearing seat under a 4.5 kN landing impact."
          />
          <StaticFigure
            src="./assets/images/pub/actuator_fatigue_thermal_margin.png"
            alt="Al 7075-T6 S-N cyclic shock life and continuous stator thermal headroom"
            figureNumber="Figure 5.5"
            caption="Al 7075-T6 cyclic shock fatigue life (>2M shocks) and continuous motor thermal headroom below the 105 C magnet limit."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};

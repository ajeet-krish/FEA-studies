import React from 'react';
import {
  CartesianGrid,
  Legend,
  Line,
  LineChart,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  InteractivePlotFrame,
  MarginNote,
  MonographChapter,
  ReportSection,
  StaticFigure,
  StudyMetadataStrip,
  WideBand,
} from '../components/ReportPrimitives';
import { useBenchmarksData } from '../lib/useFeaData';

export const BrakeRotorPage: React.FC = () => {
  const { data: benchmarks } = useBenchmarksData();
  const meta = benchmarks?.brake_rotor;
  const trans = benchmarks?.brake_rotor_transient;

  const dofs = meta?.dof ? Number(meta.dof).toLocaleString() : '160,704';
  const nodes = meta?.nodes ? Number(meta.nodes).toLocaleString() : '53,568';
  const elems = meta?.elements ? Number(meta.elements).toLocaleString() : '27,363';
  const tTrack = meta?.T_track_max_c ? `${Number(meta.T_track_max_c).toFixed(1)} C` : '223.4 C';
  const tHat = meta?.T_hat_avg_c ? `${Number(meta.T_hat_avg_c).toFixed(1)} C` : '26.9 C';
  const maxVm = meta?.max_von_mises_mpa ? `${Number(meta.max_von_mises_mpa).toFixed(1)} MPa` : '299.8 MPa';
  const fos = meta?.fos ? Number(meta.fos).toFixed(2) : '1.07';
  const maxDisp = meta?.max_disp_mm ? `${Number(meta.max_disp_mm).toFixed(2)} mm` : '0.43 mm';

  const chartData =
    trans?.times_s.map((t, i) => ({
      time: Number(t.toFixed(2)),
      trackC: Number(trans.track_max_c[i].toFixed(1)),
      hatC: Number(trans.hat_avg_c[i].toFixed(1)),
    })) ?? [];

  return (
    <MonographChapter
      chapterLabel="Chapter 08 · Case Study 8"
      title="Supercar Vented & Cross-Drilled Brake Rotor"
      lead="What happens inside a racing brake disc during a 3-second emergency stop from 200 mph? This 3D time-stepping simulation tracks 260 kW of friction heat, air rushing through internal cooling vanes, centrifugal spin forces, and caliper drag."
    >
      <StudyMetadataStrip
        cadFile="brake_rotor.step"
        driverFile="main_brake_rotor.cpp"
        meshSummary="3D T10 G3000 Cast Iron"
        solverSummary="Transient Thermal + Spin/Drag"
      />
      <ReportSection number="8.1" title="Why Racing Brakes Crack Under Thermal Shock">
        <MarginNote label="Bearing Shield">
          260 kW stop heats the friction track to 223.4 C in 3 s while the vented hat holds wheel bearings at 26.9 C.
        </MarginNote>
        <p>
          During hard track braking, a single front brake rotor absorbs hundreds of kilowatts of kinetic energy in just
          a few seconds. The outer rubbing track heats up almost instantly, while the central wheel-mounting hat stays
          near ambient temperature. Because hot metal tries to expand against a cool center, huge thermal stresses form
          around the cooling holes and vanes, on top of centrifugal spin forces at 2,580 RPM.
        </p>
        <p>
          CrucibleFEA models a full cast-iron rotor (<code className="text-xs">brake_rotor.step</code>) with 18 internal
          radial cooling vanes, 24 spiral cross-drilled holes, and a 5-lug mounting hat ({nodes} nodes, {elems} curved blocks,{' '}
          {dofs} unknowns).
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="brake_rotor.json"
          figureNumber="Figure 8.1"
          caption="Interactive 3D brake rotor after 3 seconds of hard braking. Watch the 223.3 C hot friction ring contrast against the cool 27.0 C wheel hub, or switch to Stress."
          defaultField="temperature"
          defaultColormap="coolwarm"
          temperatureUnit="K"
        />
      </WideBand>

      <ReportSection number="8.2" title="3-Second Time-Stepping Heat & Spin Physics">
        <p>
          Instead of assuming steady heat, CrucibleFEA steps forward in 0.30-second increments over a 3.0-second stop
          with 260 kW initial braking power, airflow cooling through the internal vanes, and infrared radiation. It then
          adds centrifugal outward pull (<code className="text-xs">omega = 270 rad/s</code>) and 7.5 kN of brake-pad
          drag force:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{C}\frac{d\mathbf{T}}{dt} + \mathbf{K}\mathbf{T} = \mathbf{f}(t), \qquad \mathbf{b}_{\text{spin}}(\mathbf{x}) = \rho \omega^2 \begin{bmatrix} x & y & 0 \end{bmatrix}^T`}
          eqNumber="8.1"
          caption="Time-stepping heat-capacity equation for the 3-second stop and position-dependent centrifugal spin body force."
        />
      </ReportSection>

      {chartData.length > 0 && (
        <WideBand>
          <InteractivePlotFrame
            figureNumber="Figure 8.2"
            caption="Temperature rise over the 3-second emergency stop: the rubbing track spikes to 223.3 C while the central wheel hub stays cool at 27.0 C."
          >
            <div className="h-64 w-full">
              <ResponsiveContainer width="100%" height="100%">
                <LineChart data={chartData} margin={{ top: 8, right: 16, left: 0, bottom: 4 }}>
                  <CartesianGrid strokeDasharray="3 3" stroke="var(--rule-hairline)" />
                  <XAxis dataKey="time" tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" s" />
                  <YAxis tick={{ fontSize: 11 }} stroke="var(--ink-muted)" unit=" C" />
                  <Tooltip contentStyle={{ backgroundColor: 'var(--bg-plate)', borderColor: 'var(--rule-hairline)', fontSize: 11 }} />
                  <Legend wrapperStyle={{ fontSize: 11 }} />
                  <Line type="monotone" dataKey="trackC" name="Friction Track Max (C)" stroke="#B83A2D" strokeWidth={2.5} dot={{ r: 3 }} />
                  <Line type="monotone" dataKey="hatC" name="Wheel Hub Hat Avg (C)" stroke="#1B4965" strokeWidth={2} dot={{ r: 2 }} />
                </LineChart>
              </ResponsiveContainer>
            </div>
          </InteractivePlotFrame>
        </WideBand>
      )}

      <BooktabsTable
        tableNumber="Table 8.1"
        caption="Cast-iron rotor properties and 3-second braking test conditions."
        columns={[
          { key: 'param', header: 'Setting' },
          { key: 'val', header: 'Value', align: 'right', mono: true },
        ]}
        rows={[
          { param: 'Rotor Material', val: 'High-Carbon Cast Iron (Strength limit = 320 MPa)' },
          { param: 'Peak Braking Power', val: '260 kW over 3.0 s stop (0.30 s time steps)' },
          { param: 'Wheel Spin / Pad Drag', val: '270 rad/s (~2,580 RPM) + 7.5 kN caliper drag' },
          { param: 'Model Detail', val: `${nodes} nodes / ${elems} blocks (${dofs} unknowns)` },
        ]}
      />

      <ReportSection number="8.3" title="Thermal Gradient & Structural Margin">
        <p>
          In three seconds of braking, the friction track climbs from 27 C to <strong>{tTrack}</strong> while the
          recessed wheel hub stays at <strong>{tHat}</strong>. Combined thermal expansion, centrifugal spin, and caliper
          drag produce <strong>{maxDisp}</strong> max deflection and <strong>{maxVm}</strong> peak stress, leaving a{' '}
          <strong>{fos}x safety margin</strong> below cast-iron yield.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 8.2"
        caption="Summary of 3-second braking temperatures, distortion, and stress margin."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'value', header: 'Result', align: 'right', mono: true },
          { key: 'notes', header: 'What It Means' },
        ]}
        rows={[
          { metric: 'Peak Friction Track Temp', value: tTrack, notes: '196 C temperature jump in 3 seconds' },
          { metric: 'Wheel Hub Hat Temp', value: tHat, notes: 'Recessed hat stays cool, protecting wheel bearings' },
          { metric: 'Max Rotor Distortion', value: maxDisp, notes: 'Outward thermal + centrifugal expansion' },
          { metric: 'Peak Combined Stress / Margin', value: `${maxVm} / ${fos}x`, notes: 'Thermal shock + spin + caliper drag' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/brake_rotor_contour_fields.png"
          alt="3D isometric braking temperature and combined Von Mises stress contours on the vented brake rotor"
          figureNumber="Figure 8.3"
          caption="3D isometric contours of 3.0 s hard-braking temperature (223.4 C track vs 26.9 C hat) and combined thermal-spin-drag stress (299.8 MPa peak)."
        />
        <StaticFigure
          src="./assets/images/pub/brake_rotor_transient_shock.png"
          alt="3-second hard braking thermal shock transient on track vs hub hat"
          figureNumber="Figure 8.4"
          caption="3.0 s hard-braking thermal transient showing the friction track surging to 223.4 C while the vented hat keeps wheel bearings cool at 26.9 C."
        />
        <div className="grid grid-cols-1 gap-6 pt-4 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/brake_rotor_radial_profile.png"
            alt="Radial temperature and Von Mises stress distribution across brake rotor"
            figureNumber="Figure 8.5"
            caption="Radial temperature and combined thermal-spin-drag stress profile from the hub pilot bore (34 mm) to outer rim (175 mm)."
          />
          <StaticFigure
            src="./assets/images/pub/brake_rotor_stress_budget_fatigue.png"
            alt="Full-rotor nodal stress spectrum and G3000 cast-iron margin breakdown"
            figureNumber="Figure 8.6"
            caption="Nodal stress distribution across all 53,568 nodes and structural margin against the 320 MPa G3000 cast-iron yield limit."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};

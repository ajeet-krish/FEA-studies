import React from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import {
  BooktabsTable,
  MonographChapter,
  ReportSection,
  StaticFigure,
  WideBand,
} from '../components/ReportPrimitives';

export const NonlinearPage: React.FC = () => {
  return (
    <MonographChapter
      chapterLabel="Chapter 14 · Large Bending"
      title="Large Bending & Geometric Stiffening"
      lead="Simple textbook math assumes parts barely move. When a flexible rubber or composite beam bends dramatically, simple math misses the fact that the tip pulls inward and the beam gets stiffer as it stretches."
    >
      <ReportSection number="14.1" title="Why Simple Linear Math Breaks Down">
        <p>
          Standard linear simulation assumes a part stays in roughly the same shape before and after you push on it. If
          a flexible 1-meter rubber beam bends downward by more than 20 cm, simple linear math predicts the tip moves
          straight down without pulling inward, which would magically stretch the beam longer than its real length.
        </p>
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="nonlinear.json"
          figureNumber="Figure 14.1"
          caption="Interactive large-deflection beam. Click Ref in the bottom bar to compare the deeply bent shape against the original straight beam."
          defaultField="displacement"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="14.2" title="Updating the Shape Step-by-Step">
        <p>
          To handle big bends accurately, CrucibleFEA applies the load in six small steps and updates the beam's tilted
          geometry at every step using a Newton-Raphson loop. This captures true membrane stiffening as the beam
          curves:
        </p>
        <MathBlock
          tex={String.raw`\mathbf{E} = \frac{1}{2}\left(\mathbf{F}^T\mathbf{F} - \mathbf{I}\right), \qquad \mathbf{K}_T = \mathbf{K}_{\text{mat}}(\mathbf{u}) + \mathbf{K}_\sigma(\mathbf{S})`}
          eqNumber="14.1"
          caption="Large-deformation strain measure and updated stiffness matrix used at each load step."
        />
      </ReportSection>

      <ReportSection number="14.3" title="Measured Tip Pull-Back & Convergence">
        <p>
          The nonlinear solver converges cleanly to a residual of 1.47e-7. At full load, the beam bends down by 0.210 m
          (slightly stiffer than the 0.213 m linear estimate) and its tip pulls inward by -0.0270 m (-27 mm) to
          preserve its true length.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 14.1"
        caption="Comparison between simple linear math and step-by-step nonlinear simulation."
        columns={[
          { key: 'metric', header: 'Measurement' },
          { key: 'lin', header: 'Simple Linear', align: 'right', mono: true },
          { key: 'nl', header: 'Step-by-Step Nonlinear', align: 'right', mono: true },
        ]}
        rows={[
          { metric: 'Vertical Tip Drop', lin: '0.213 m', nl: '0.210 m' },
          { metric: 'Inward Tip Pull-Back', lin: '0.000 m (missed)', nl: '-0.0270 m (-27 mm)' },
          { metric: 'Peak Stress', lin: '0.73 MPa', nl: '0.72 MPa' },
          { metric: 'Solver Convergence', lin: 'Single step', nl: '1.47e-7 residual' },
        ]}
      />

      <WideBand>
        <StaticFigure
          src="./assets/images/pub/nonlinear_validation.png"
          alt="Total Lagrangian load-deflection and true deformed centerline"
          figureNumber="Figure 14.2"
          caption="Load vs. deflection curves and the true 1:1 curved beam shape showing how the tip swings inward as it bends."
        />
        <div className="pt-4">
          <StaticFigure
            src="./assets/images/nonlinear/simulations/nonlinear_deformed.png"
            alt="Static Matplotlib deformed configuration of nonlinear cantilever"
            figureNumber="Figure 14.3"
            caption="Side-by-side comparison of the bent mesh showing inward tip pull-back."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};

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

export const ContactPage: React.FC = () => {
  return (
    <MonographChapter
      chapterLabel="Chapter 15 · Touching Surfaces"
      title="Contact Mechanics (Stopping Parts Passing Through Each Other)"
      lead="When two real parts press together, they push back instead of passing through each other like ghosts. This test simulates a curved aluminum block squishing onto a rigid flat floor."
    >
      <ReportSection number="15.1" title="The Non-Penetration Rule">
        <p>
          In standard simulations, surfaces only feel forces you explicitly type in. If you push a curved block down onto
          a floor without contact detection, the virtual block will pass straight through the floor. Contact mechanics
          automatically detects which points touch the floor, pushes back just enough to stop overlap, and lets the
          outer edges lift off freely.
        </p>
        <MathBlock
          tex={String.raw`g_n(\mathbf{u}) = y_{\text{node}} + u_y - y_{\text{rigid}} \ge 0, \qquad \mathbf{K}_{\text{eff}} = \mathbf{K} + \sum_{i \in \mathcal{A}} k_p\,\mathbf{n}_i \mathbf{n}_i^T`}
          eqNumber="15.1"
          caption="Gap check ensuring the block stays above the floor, plus contact springs added only at touching nodes."
        />
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="contact.json"
          figureNumber="Figure 15.1"
          caption="Interactive stress view of the curved aluminum block pressed onto a flat floor with 50,000 N (about 5 tons) of downward force."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="15.2" title="Automatic Contact Patch & Force Balance">
        <p>
          Starting with a trial guess, CrucibleFEA releases any points that try to stick/pull and locks in any points
          that try to sink into the floor. In just 5 iterations, the contact patch stabilizes cleanly: the middle 11 of
          17 bottom points press firmly against the floor while the curved outer edges lift off.
        </p>
        <p>
          Total upward floor reaction equals 50,000.00 N, balancing the 50,000.00 N downward load to within 1.5e-12%,
          with maximum surface overlap held below 0.00007 mm.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 15.1"
        caption="Contact patch convergence, overlap bound, and force balance check."
        columns={[
          { key: 'metric', header: 'Check' },
          { key: 'val', header: 'CrucibleFEA', align: 'right', mono: true },
          { key: 'ref', header: 'What It Proves' },
        ]}
        rows={[
          { metric: 'Downward Force Applied', val: '50,000.00 N', ref: 'About 5 tons pressing on top edge' },
          { metric: 'Upward Floor Reaction', val: '50,000.00 N', ref: 'Exact force balance (1.5e-12% error)' },
          { metric: 'Touching Bottom Points', val: '11 / 17', ref: 'Center flattens, curved edges lift off' },
          { metric: 'Max Surface Overlap', val: '6.55e-8 m', ref: 'Virtually zero penetration (< 0.0001 mm)' },
          { metric: 'Solver Steps', val: '5 iterations', ref: 'Fast, stable contact detection' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/contact_interface_profile.png"
            alt="Bottom interface contact stress and normal displacement profile"
            figureNumber="Figure 15.2"
            caption="Contact pressure across the 11 touching center points and upward lift-off at the outer edges."
          />
          <StaticFigure
            src="./assets/images/contact/simulations/contact_stress_contour.png"
            alt="Static Matplotlib contact stress contour"
            figureNumber="Figure 15.3"
            caption="Stress map showing smooth compression spreading upward from the flattened contact zone."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};

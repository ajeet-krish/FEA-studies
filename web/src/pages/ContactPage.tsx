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
      chapterLabel="Chapter 05 · Boundary Nonlinearity"
      title="Frictionless Active-Set Contact Mechanics"
      lead="Plane-strain elastic contact of a crowned aluminum block pressed against a rigid flat foundation, solved using an iterative active-set normal penalty algorithm."
    >
      <ReportSection number="5.1" title="Signorini Non-Penetration Condition">
        <p>
          Contact mechanics introduces inequality constraints along the candidate boundary: nodes may separate
          freely into positive gap, or transmit compressive normal reaction without penetrating the rigid obstacle.
          A 1.0 m x 0.5 m aluminum block (E = 70 GPa, nu = 0.33, plane strain) with a crowned lower profile is loaded
          along its top edge by a 50,000 N downward resultant.
        </p>
        <MathBlock
          tex={String.raw`g_n(\mathbf{u}) = y_{\text{node}} + u_y - y_{\text{rigid}} \ge 0, \qquad \mathbf{K}_{\text{eff}} = \mathbf{K} + \sum_{i \in \mathcal{A}} k_p\,\mathbf{n}_i \mathbf{n}_i^T`}
          eqNumber="5.1"
          caption="Signorini gap function and active-set normal penalty stiffness update over contacting boundary nodes A."
        />
      </ReportSection>

      <WideBand>
        <FeaViewport
          datasetFile="contact.json"
          figureNumber="Figure 5.1"
          caption="Interactive Von Mises stress and vertical compression field on the crowned aluminum contact block."
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      </WideBand>

      <ReportSection number="5.2" title="Active-Set Convergence & Equilibrium Verification">
        <p>
          Starting from an initial trial contact set, nodes exhibiting tensile reaction forces are released and nodes
          violating non-penetration are added until the active set stabilizes. Convergence is achieved monotonically
          in 5 iterations, leaving 11 of 17 bottom nodes in active compression while the outer crowned shoulders lift
          cleanly off the rigid plane.
        </p>
        <p>
          Global vertical force equilibrium holds to 1.5e-12% error (50,000.00 N reaction balancing the 50,000.00 N
          applied load), with maximum normal penetration bounded at 6.55e-8 m.
        </p>
      </ReportSection>

      <BooktabsTable
        tableNumber="Table 5.1"
        caption="Contact patch convergence, penetration bound, and global equilibrium verification."
        columns={[
          { key: 'metric', header: 'Verification Metric' },
          { key: 'val', header: 'CrucibleFEA', align: 'right', mono: true },
          { key: 'ref', header: 'Acceptance Criterion' },
        ]}
        rows={[
          { metric: 'Applied Downward Load', val: '50,000.00 N', ref: 'Prescribed top edge traction' },
          { metric: 'Total Contact Reaction', val: '50,000.00 N', ref: '1.5e-12% equilibrium residual' },
          { metric: 'Active Contact Nodes', val: '11 / 17', ref: 'Center patch closed, edges open' },
          { metric: 'Max Normal Penetration', val: '6.55e-8 m', ref: 'Below 1.0e-6 m tolerance' },
          { metric: 'Active-Set Iterations', val: '5', ref: 'Zero cycling / stable patch' },
        ]}
      />

      <WideBand>
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <StaticFigure
            src="./assets/images/pub/contact_interface_profile.png"
            alt="Bottom interface contact stress and normal displacement profile"
            figureNumber="Figure 9.2"
            caption="Bottom-boundary normal compressive stress and vertical liftoff displacement across the active 11-node contact patch."
          />
          <StaticFigure
            src="./assets/images/contact/simulations/contact_stress_contour.png"
            alt="Static Matplotlib contact stress contour"
            figureNumber="Figure 9.3"
            caption="Static Matplotlib Von Mises contour highlighting Hertzian-like stress concentration across the active contact patch."
          />
        </div>
      </WideBand>
    </MonographChapter>
  );
};

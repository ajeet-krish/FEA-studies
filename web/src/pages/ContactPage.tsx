import React from 'react';
import { FeaViewport } from '../components/FeaViewport';
import { MathBlock } from '../components/MathBlock';
import { KpiGrid, SectionCard, SpecTable, StatusBadge } from '../components/ReportPrimitives';
import { SplitStudioLayout } from '../components/SplitStudioLayout';

export const ContactPage: React.FC = () => {
  return (
    <SplitStudioLayout
      eyebrow="Multiphysics · Boundary Nonlinearity"
      title="Frictionless Active-Set Contact Mechanics"
      subtitle="Crowned aluminum block (E = 70 GPa) pressed against a rigid flat foundation at z = 0 with 50 kN total load, solved via iterative active-set normal penalty enforcement."
      badge="1.5e-12% EQ ERROR · VERIFIED"
      viewport={
        <FeaViewport
          datasetFile="contact.json"
          title="Crowned Block Contact · Von Mises & Vertical Compression"
          defaultField="von_mises"
          defaultColormap="turbo"
        />
      }
      report={
        <>
          <KpiGrid
            cols={2}
            items={[
              { label: 'Active Contact Patch', value: '11 / 17 nodes', detail: 'Outer crown lifted off', accent: 'primary' },
              { label: 'Reaction Force', value: '50,000.00 N', detail: '1.5e-12% eq. residual', accent: 'emerald' },
              { label: 'Max Penetration', value: '6.55e-8 m', detail: 'Sub-micron tolerance', accent: 'amber' },
              { label: 'Active-Set Iters', value: '5 iterations', detail: 'Monotonic patch convergence', accent: 'neutral' },
            ]}
          />

          <SectionCard
            title="Signorini Non-Penetration & Penalty Enforcement"
            subtitle="Only nodes with negative normal gap enter the active contact stiffness matrix."
          >
            <MathBlock
              tex={String.raw`g_n(\mathbf{u}) = y_{\text{node}} + u_y - y_{\text{rigid}} \ge 0, \qquad \mathbf{K}_{\text{eff}} = \mathbf{K} + \sum_{i \in \mathcal{A}} k_p\,\mathbf{n}_i \mathbf{n}_i^T`}
              caption="Active set A updates each iteration until the set of contacting nodes stabilizes with zero tensile contact forces."
            />
          </SectionCard>

          <SpecTable
            caption="Contact Equilibrium & Convergence Verification"
            columns={[
              { key: 'metric', header: 'Metric' },
              { key: 'val', header: 'CrucibleFEA', align: 'right', mono: true },
              { key: 'status', header: 'Status', align: 'right' },
            ]}
            rows={[
              { metric: 'Domain & Crown', val: '1.0 m x 0.5 m (plane strain)', status: <StatusBadge label="SPEC" tone="info" /> },
              { metric: 'Applied Downward Load', val: '50,000.00 N', status: <StatusBadge label="INPUT" tone="info" /> },
              { metric: 'Total Contact Reaction', val: '50,000.00 N (1.5e-12% err)', status: <StatusBadge label="PASS" tone="pass" /> },
              { metric: 'Active Contact Nodes', val: '11 / 17 bottom nodes', status: <StatusBadge label="PASS" tone="pass" /> },
              { metric: 'Max Normal Penetration', val: '6.55e-8 m (< 1e-6 m)', status: <StatusBadge label="PASS" tone="pass" /> },
              { metric: 'Active-Set Convergence', val: '5 iterations', status: <StatusBadge label="PASS" tone="pass" /> },
            ]}
          />
        </>
      }
    />
  );
};

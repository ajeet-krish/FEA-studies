import React, { Fragment } from 'react';
import { ArrowDown, ArrowRight } from 'lucide-react';

const STAGES = [
  {
    index: '01',
    title: 'CAD and Mesh',
    tag: 'Geometry',
    steps: [
      'CAD geometry (.step, .brep, .iges)',
      'anvil-mesh inspect, plan, generate',
      'MSH 4.1 T10 solid mesh or fluid mesh',
    ],
  },
  {
    index: '02',
    title: 'Coupled Exchange',
    tag: 'Optional',
    steps: [
      'vortex-cfd steady, RANS, or CHT run',
      'export-surface wall fields',
      'fsi-cht-exchange-v1 bundle with fields_hash',
      'k-NN inverse-distance mapping with SpatialGrid',
    ],
  },
  {
    index: '03',
    title: 'CrucibleFEA Gate',
    tag: 'Validate to run',
    steps: [
      'inspect mesh and physical sets',
      'validate schema, BCs, projection distance',
      'plan budget, assumptions, confirmations_needed, plan_hash',
      'approval-gated run and cached reuse',
    ],
  },
  {
    index: '04',
    title: 'Verified Output',
    tag: 'Fail closed',
    steps: [
      'mandatory checks: residual, equilibrium, reactions',
      'energy balance, stress sanity, solver convergence',
      'report.html, PNG plots, result.json, vv_manifest.json',
    ],
  },
];

export const SolverPipelineDiagram: React.FC = () => (
  <figure className="my-2">
    <div className="border border-[var(--rule-hairline)] bg-[var(--bg-plate)] p-4 sm:p-5">
      <div className="flex flex-col gap-3 lg:flex-row lg:items-stretch">
        {STAGES.map((stage, idx) => (
          <Fragment key={stage.index}>
            {idx > 0 && (
              <div className="flex shrink-0 items-center justify-center text-[var(--ink-muted)]">
                <ArrowDown className="h-4 w-4 lg:hidden" aria-hidden="true" />
                <ArrowRight className="hidden h-4 w-4 lg:block" aria-hidden="true" />
              </div>
            )}
            <div className="flex-1 border border-[var(--rule-hairline)] p-3">
              <div className="flex items-baseline justify-between gap-2 border-b border-[var(--rule-hairline)] pb-2">
                <span className="font-mono text-[10px] uppercase tracking-wider text-[var(--accent-blueprint)]">
                  {stage.index}
                </span>
                <span className="font-serif-body text-sm font-semibold tracking-tight text-[var(--ink-primary)]">
                  {stage.title}
                </span>
              </div>
              <div className="mt-1 font-mono text-[10px] uppercase tracking-wider text-[var(--ink-muted)]">
                {stage.tag}
              </div>
              <ul className="mt-2 space-y-1.5">
                {stage.steps.map((step) => (
                  <li
                    key={step}
                    className="flex gap-2 font-mono text-[11px] leading-relaxed text-[var(--ink-secondary)]"
                  >
                    <span className="text-[var(--ink-muted)]" aria-hidden="true">
                      ·
                    </span>
                    <span>{step}</span>
                  </li>
                ))}
              </ul>
            </div>
          </Fragment>
        ))}
      </div>

      <div className="mt-4 grid gap-3 border-t border-[var(--rule-hairline)] pt-4 sm:grid-cols-2">
        <div className="border-l-2 border-[var(--accent-blueprint)] pl-3">
          <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--accent-blueprint)]">
            Exit 0 · Verified
          </div>
          <p className="mt-1 font-sans-ui text-xs leading-relaxed text-[var(--ink-secondary)]">
            Mandatory checks pass. The run emits report.html, PNG plots, result.json, and
            vv_manifest.json.
          </p>
        </div>
        <div className="border-l-2 border-[var(--accent-vermilion)] pl-3">
          <div className="font-mono text-[10px] uppercase tracking-wider text-[var(--accent-vermilion)]">
            Exit 8 · Fail closed
          </div>
          <p className="mt-1 font-sans-ui text-xs leading-relaxed text-[var(--ink-secondary)]">
            A mandatory check fails. No plots and no verified claim are issued.
          </p>
        </div>
      </div>
    </div>
    <figcaption className="mt-2 font-sans-ui text-xs leading-relaxed text-[var(--ink-muted)]">
      <span className="font-semibold text-[var(--ink-primary)]">Figure 0.2:</span> Fail-closed
      solver workflow from CAD and mesh preparation through the approval gate to verified reports.
      Coupling stages are optional and exchange fields through fsi-cht-exchange-v1.
    </figcaption>
  </figure>
);

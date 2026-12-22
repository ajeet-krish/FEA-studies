import React from 'react';
import { Link } from 'react-router-dom';
import { ArrowRight } from 'lucide-react';
import {
  BooktabsTable,
  MonographChapter,
  ReportSection,
} from '../components/ReportPrimitives';
import { CASE_STUDY_ITEMS } from '../lib/navItems';
import { SITE_LINKS } from '../lib/siteLinks';

const DOMAIN_ORDER = ['Aerospace', 'Space', 'Robotics', 'Motorsport'];

const caseStudies = [...CASE_STUDY_ITEMS].sort((a, b) => {
  const domainDiff = DOMAIN_ORDER.indexOf(a.domain ?? '') - DOMAIN_ORDER.indexOf(b.domain ?? '');
  if (domainDiff !== 0) return domainDiff;
  return Number(a.chapter) - Number(b.chapter);
});

const actionButtonClass =
  'inline-flex items-center gap-1.5 rounded-[2px] border border-[var(--rule-hairline)] bg-[var(--bg-plate)] px-3 py-1.5 font-sans-ui text-xs font-medium text-[var(--ink-primary)] transition hover:bg-[var(--ink-primary)] hover:text-[var(--bg-canvas)] active:translate-y-px';

export const CaseStudiesPage: React.FC = () => {
  return (
    <MonographChapter
      chapterLabel="Case Studies · Section Overview"
      title="Aerospace, Space and Robotics Case Studies"
      lead="Twelve hardware studies apply CrucibleFEA to brackets, rocket chambers, spacecraft mounts, robot joints, Mars wheels, race-car parts, and a coupled aero wing. Each chapter starts from parametric CAD, states the load case in plain English, and shows the verified result."
    >
      <ReportSection number="CS.1" title="What These Studies Show">
        <p>
          Every study starts from a CAD model in cad/ and a C++20 driver in studies/. The driver meshes
          or imports the geometry, applies loads and boundary conditions, calls the crucible_fea library,
          and writes results that scripts export for the interactive viewports and plots on each page.
          Each chapter includes its CAD file, driver source, mesh summary, solver summary, and a live 3D
          viewer where a dataset is available.
        </p>
        <p>
          All twelve studies were generated with the pinned {SITE_LINKS.solverTagPinned} solver. They are
          application validation: they show the solver handling real-shaped hardware and coupled load
          cases. Solver-owned verification benchmarks from current product main sit on the{' '}
          <Link
            to="/"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            Solver Product Guide
          </Link>
          , and the study benchmark and method chapters are indexed in{' '}
          <Link
            to="/validation"
            className="text-[var(--accent-blueprint)] underline-offset-2 hover:underline"
          >
            Validation &amp; Verification
          </Link>
          .
        </p>
      </ReportSection>

      <ReportSection number="CS.2" title="Case Study Index">
        <BooktabsTable
          wide
          tableNumber="Table CS.1"
          caption="All twelve hardware case studies grouped by domain, with material systems and plain-English summaries."
          columns={[
            { key: 'ch', header: 'Chapter', mono: true },
            { key: 'study', header: 'Study' },
            { key: 'domain', header: 'Domain' },
            { key: 'material', header: 'Material System' },
            { key: 'scope', header: 'Plain-English Summary' },
          ]}
          rows={caseStudies.map((item) => ({
            ch: item.chapter,
            study: (
              <Link
                to={item.path}
                className="font-serif-body text-sm font-semibold text-[var(--ink-primary)] underline-offset-2 hover:text-[var(--accent-blueprint)] hover:underline"
              >
                {item.label}
              </Link>
            ),
            domain: item.domain ?? '',
            material: item.material ?? '',
            scope: item.summary,
          }))}
        />
      </ReportSection>

      <div className="mx-auto flex max-w-[74ch] flex-wrap gap-2.5">
        <Link to="/" className={actionButtonClass}>
          <span>Solver Product Guide</span>
          <ArrowRight className="h-3 w-3" />
        </Link>
        <Link to="/validation" className={actionButtonClass}>
          <span>Validation &amp; Verification</span>
          <ArrowRight className="h-3 w-3" />
        </Link>
      </div>
    </MonographChapter>
  );
};

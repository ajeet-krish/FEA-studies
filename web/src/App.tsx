import React, { Suspense, lazy } from 'react';
import { HashRouter, Navigate, Route, Routes } from 'react-router-dom';
import { AppShell } from './components/AppShell';

const HomePage = lazy(() => import('./pages/HomePage').then((m) => ({ default: m.HomePage })));
const CaseStudiesPage = lazy(() =>
  import('./pages/CaseStudiesPage').then((m) => ({ default: m.CaseStudiesPage }))
);
const ValidationPage = lazy(() =>
  import('./pages/ValidationPage').then((m) => ({ default: m.ValidationPage }))
);
const LugBracketPage = lazy(() => import('./pages/LugBracketPage').then((m) => ({ default: m.LugBracketPage })));
const NozzleThermoelasticPage = lazy(() =>
  import('./pages/NozzleThermoelasticPage').then((m) => ({ default: m.NozzleThermoelasticPage }))
);
const RegenChamberPage = lazy(() =>
  import('./pages/RegenChamberPage').then((m) => ({ default: m.RegenChamberPage }))
);
const BipodFlexurePage = lazy(() =>
  import('./pages/BipodFlexurePage').then((m) => ({ default: m.BipodFlexurePage }))
);
const ActuatorHousingPage = lazy(() =>
  import('./pages/ActuatorHousingPage').then((m) => ({ default: m.ActuatorHousingPage }))
);
const CubeSatRadiatorPage = lazy(() =>
  import('./pages/CubeSatRadiatorPage').then((m) => ({ default: m.CubeSatRadiatorPage }))
);
const GridFinPage = lazy(() =>
  import('./pages/GridFinPage').then((m) => ({ default: m.GridFinPage }))
);
const BrakeRotorPage = lazy(() =>
  import('./pages/BrakeRotorPage').then((m) => ({ default: m.BrakeRotorPage }))
);
const CompliantGripperPage = lazy(() =>
  import('./pages/CompliantGripperPage').then((m) => ({ default: m.CompliantGripperPage }))
);
const RoverWheelPage = lazy(() =>
  import('./pages/RoverWheelPage').then((m) => ({ default: m.RoverWheelPage }))
);
const SuspensionUprightPage = lazy(() =>
  import('./pages/SuspensionUprightPage').then((m) => ({ default: m.SuspensionUprightPage }))
);
const GtWingFsiPage = lazy(() =>
  import('./pages/GtWingFsiPage').then((m) => ({ default: m.GtWingFsiPage }))
);
const ModalPage = lazy(() => import('./pages/ModalPage').then((m) => ({ default: m.ModalPage })));
const NonlinearPage = lazy(() => import('./pages/NonlinearPage').then((m) => ({ default: m.NonlinearPage })));
const ContactPage = lazy(() => import('./pages/ContactPage').then((m) => ({ default: m.ContactPage })));
const BendingAdaptivityPage = lazy(() =>
  import('./pages/BendingAdaptivityPage').then((m) => ({ default: m.BendingAdaptivityPage }))
);
const ThermalSuitePage = lazy(() =>
  import('./pages/ThermalSuitePage').then((m) => ({ default: m.ThermalSuitePage }))
);
const VerificationScalingPage = lazy(() =>
  import('./pages/VerificationScalingPage').then((m) => ({ default: m.VerificationScalingPage }))
);

const RouteFallback: React.FC = () => (
  <div className="mx-auto max-w-[74ch] py-16 font-mono text-xs text-[var(--ink-muted)]">
    Loading chapter...
  </div>
);

export const App: React.FC = () => {
  return (
    <HashRouter>
      <AppShell>
        <Suspense fallback={<RouteFallback />}>
          <Routes>
            <Route path="/" element={<HomePage />} />
            <Route path="/case-studies" element={<CaseStudiesPage />} />
            <Route path="/validation" element={<ValidationPage />} />
            <Route path="/lug-bracket" element={<LugBracketPage />} />
            <Route path="/nozzle-thermoelastic" element={<NozzleThermoelasticPage />} />
            <Route path="/regen-chamber" element={<RegenChamberPage />} />
            <Route path="/bipod-flexure" element={<BipodFlexurePage />} />
            <Route path="/actuator-housing" element={<ActuatorHousingPage />} />
            <Route path="/cubesat-radiator" element={<CubeSatRadiatorPage />} />
            <Route path="/grid-fin" element={<GridFinPage />} />
            <Route path="/brake-rotor" element={<BrakeRotorPage />} />
            <Route path="/compliant-gripper" element={<CompliantGripperPage />} />
            <Route path="/rover-wheel" element={<RoverWheelPage />} />
            <Route path="/suspension-upright" element={<SuspensionUprightPage />} />
            <Route path="/gt-wing-fsi" element={<GtWingFsiPage />} />
            <Route path="/modal" element={<ModalPage />} />
            <Route path="/nonlinear" element={<NonlinearPage />} />
            <Route path="/contact" element={<ContactPage />} />
            <Route path="/bending-adaptivity" element={<BendingAdaptivityPage />} />
            <Route path="/thermal-suite" element={<ThermalSuitePage />} />
            <Route path="/verification" element={<VerificationScalingPage />} />
            <Route path="*" element={<Navigate to="/" replace />} />
          </Routes>
        </Suspense>
      </AppShell>
    </HashRouter>
  );
};

export default App;

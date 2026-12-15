import React, { Suspense, lazy } from 'react';
import { HashRouter, Navigate, Route, Routes } from 'react-router-dom';
import { AppShell } from './components/AppShell';

const HomePage = lazy(() => import('./pages/HomePage').then((m) => ({ default: m.HomePage })));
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
            <Route path="/lug-bracket" element={<LugBracketPage />} />
            <Route path="/nozzle-thermoelastic" element={<NozzleThermoelasticPage />} />
            <Route path="/regen-chamber" element={<RegenChamberPage />} />
            <Route path="/bipod-flexure" element={<BipodFlexurePage />} />
            <Route path="/actuator-housing" element={<ActuatorHousingPage />} />
            <Route path="/cubesat-radiator" element={<CubeSatRadiatorPage />} />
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

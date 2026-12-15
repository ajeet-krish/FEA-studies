import React from 'react';
import { HashRouter, Navigate, Route, Routes } from 'react-router-dom';
import { AppShell } from './components/AppShell';
import { HomePage } from './pages/HomePage';
import { LugBracketPage } from './pages/LugBracketPage';
import { NozzleThermoelasticPage } from './pages/NozzleThermoelasticPage';
import { RegenChamberPage } from './pages/RegenChamberPage';
import { BipodFlexurePage } from './pages/BipodFlexurePage';
import { ActuatorHousingPage } from './pages/ActuatorHousingPage';
import { CubeSatRadiatorPage } from './pages/CubeSatRadiatorPage';
import { ModalPage } from './pages/ModalPage';
import { NonlinearPage } from './pages/NonlinearPage';
import { ContactPage } from './pages/ContactPage';
import { BendingAdaptivityPage } from './pages/BendingAdaptivityPage';
import { ThermalSuitePage } from './pages/ThermalSuitePage';
import { VerificationScalingPage } from './pages/VerificationScalingPage';

export const App: React.FC = () => {
  return (
    <HashRouter>
      <AppShell>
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
      </AppShell>
    </HashRouter>
  );
};

export default App;

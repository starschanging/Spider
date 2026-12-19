import { useEffect, useState } from 'react';
import MapView from './MapView.jsx';
import LocationPrompt from './LocationPrompt.jsx';
import PlanScreen from './screens/PlanScreen.jsx';
import ResultsScreen from './screens/ResultsScreen.jsx';
import DetailsScreen from './screens/DetailsScreen.jsx';
import PreferencesScreen from './screens/PreferencesScreen.jsx';
import SavedScreen from './screens/SavedScreen.jsx';
import { findLoops } from './api.js';

const SAVED_KEY = 'rrf-saved-routes';
const SETTINGS_KEY = 'rrf-settings';
const DEFAULT_SETTINGS = {
  km: 5,
  tolerance: 0.5,
  maxRoutes: 3,
  avoidLights: true,
  avoidMain: true,
  units: 'km',
  pace: 6,
};

function loadStored(key, fallback) {
  try {
    const text = localStorage.getItem(key);
    return text ? { ...fallback, ...JSON.parse(text) } : fallback;
  } catch {
    return fallback;
  }
}

function loadSaved() {
  try {
    return JSON.parse(localStorage.getItem(SAVED_KEY)) || [];
  } catch {
    return [];
  }
}

export default function App() {
  const [tab, setTab] = useState('plan');
  const [view, setView] = useState('plan');
  const [askLocation, setAskLocation] = useState(true);
  const [start, setStart] = useState(null);
  const [settings, setSettings] = useState(() => loadStored(SETTINGS_KEY, DEFAULT_SETTINGS));
  const [routes, setRoutes] = useState([]);
  const [selected, setSelected] = useState(0);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState('');
  const [saved, setSaved] = useState(loadSaved);
  const [shownSaved, setShownSaved] = useState(null);

  useEffect(() => {
    localStorage.setItem(SETTINGS_KEY, JSON.stringify(settings));
  }, [settings]);

  useEffect(() => {
    localStorage.setItem(SAVED_KEY, JSON.stringify(saved));
  }, [saved]);

  const updateSettings = (changes) => setSettings((current) => ({ ...current, ...changes }));

  const chooseStart = (place) => {
    setStart(place);
    setRoutes([]);
    setError('');
    setView('plan');
  };

  const generate = async () => {
    if (!start) {
      return;
    }
    setLoading(true);
    setError('');
    try {
      const data = await findLoops(start, settings);
      setRoutes(data.routes);
      setSelected(0);
      setView('results');
    } catch (problem) {
      setError(problem.message);
    } finally {
      setLoading(false);
    }
  };

  const saveRoute = (route) => {
    const entry = { ...route, id: Date.now(), savedAt: new Date().toISOString(), startLabel: start?.label || '' };
    setSaved((current) => [entry, ...current]);
  };

  const removeSaved = (id) => setSaved((current) => current.filter((route) => route.id !== id));

  const openTab = (name) => {
    setTab(name);
    setShownSaved(null);
  };

  let mapRoutes = [];
  let mapSelected = -1;
  if (tab === 'saved' && shownSaved) {
    mapRoutes = [shownSaved];
    mapSelected = 0;
  } else if (tab === 'plan' && view !== 'plan') {
    mapRoutes = routes;
    mapSelected = selected;
  }

  return (
    <div className="app">
      <aside className="sidebar">
        <header className="brand">
          <span className="brand-dot" aria-hidden="true" />
          Run Route Finder
        </header>
        <nav className="tabs" aria-label="Sections">
          {[
            ['plan', 'Plan'],
            ['preferences', 'Preferences'],
            ['saved', `Saved${saved.length ? ` (${saved.length})` : ''}`],
          ].map(([name, label]) => (
            <button
              key={name}
              className={`tab ${tab === name ? 'active' : ''}`}
              aria-current={tab === name ? 'page' : undefined}
              onClick={() => openTab(name)}
            >
              {label}
            </button>
          ))}
        </nav>
        <div className="panel">
          {tab === 'plan' && view === 'plan' && (
            <PlanScreen
              start={start}
              settings={settings}
              updateSettings={updateSettings}
              chooseStart={chooseStart}
              askForLocation={() => setAskLocation(true)}
              generate={generate}
              loading={loading}
              error={error}
              openPreferences={() => openTab('preferences')}
            />
          )}
          {tab === 'plan' && view === 'results' && (
            <ResultsScreen
              routes={routes}
              selected={selected}
              setSelected={setSelected}
              settings={settings}
              openDetails={(index) => {
                setSelected(index);
                setView('details');
              }}
              back={() => setView('plan')}
            />
          )}
          {tab === 'plan' && view === 'details' && routes[selected] && (
            <DetailsScreen
              route={routes[selected]}
              settings={settings}
              isSaved={saved.some((item) => item.name === routes[selected].name && item.km === routes[selected].km)}
              save={() => saveRoute(routes[selected])}
              back={() => setView('results')}
            />
          )}
          {tab === 'preferences' && (
            <PreferencesScreen settings={settings} updateSettings={updateSettings} done={() => openTab('plan')} />
          )}
          {tab === 'saved' && (
            <SavedScreen
              saved={saved}
              settings={settings}
              shown={shownSaved}
              show={setShownSaved}
              remove={removeSaved}
              goPlan={() => openTab('plan')}
            />
          )}
        </div>
      </aside>
      <main className="map-area">
        <MapView
          start={start}
          routes={mapRoutes}
          selected={mapSelected}
          onSelect={setSelected}
          canPickStart={tab === 'plan' && view === 'plan'}
          onPickStart={(lat, lon) => chooseStart({ lat, lon, label: 'Point on the map' })}
        />
        {!start && tab === 'plan' && (
          <div className="map-hint">Click the map to choose where your run starts</div>
        )}
      </main>
      {askLocation && (
        <LocationPrompt
          onLocated={(lat, lon) => {
            chooseStart({ lat, lon, label: 'Current location' });
            setAskLocation(false);
          }}
          onDecline={() => setAskLocation(false)}
        />
      )}
    </div>
  );
}

import { useState } from 'react';
import { searchAddress } from '../api.js';
import { formatDistance } from '../units.js';

const MIN_KM = 1;
const MAX_KM = 30;
const KM_STEP = 0.5;
const TOLERANCES = [0.25, 0.5, 1];

export default function PlanScreen({
  start,
  settings,
  updateSettings,
  chooseStart,
  askForLocation,
  generate,
  loading,
  error,
  openPreferences,
}) {
  const [query, setQuery] = useState('');
  const [results, setResults] = useState([]);
  const [searching, setSearching] = useState(false);
  const [searchError, setSearchError] = useState('');

  const search = async (event) => {
    event.preventDefault();
    if (!query.trim()) {
      return;
    }
    setSearching(true);
    setSearchError('');
    try {
      const places = await searchAddress(query.trim());
      setResults(places);
      if (places.length === 0) {
        setSearchError('No places matched that address.');
      }
    } catch (problem) {
      setSearchError(problem.message);
    } finally {
      setSearching(false);
    }
  };

  const pick = (place) => {
    chooseStart({ lat: place.lat, lon: place.lon, label: place.name.split(',').slice(0, 2).join(',') });
    setResults([]);
    setQuery('');
  };

  return (
    <div className="stack">
      <h1>Plan a loop</h1>

      {start ? (
        <div className="start-card">
          <span className="pin" aria-hidden="true" />
          <div>
            <div className="strong">{start.label}</div>
            <div className="muted">Start and finish here</div>
          </div>
          <button className="link" onClick={() => chooseStart(null)}>
            Change
          </button>
        </div>
      ) : (
        <div className="empty-start">
          <div className="strong">Where does your run start?</div>
          <button className="btn secondary full" onClick={askForLocation}>
            Use my current location
          </button>
          <form className="search" onSubmit={search}>
            <label htmlFor="address" className="sr-only">
              Address
            </label>
            <input
              id="address"
              placeholder="Type an address"
              value={query}
              onChange={(event) => setQuery(event.target.value)}
            />
            <button className="btn primary" disabled={searching}>
              {searching ? '…' : 'Search'}
            </button>
          </form>
          {searchError && <p className="error">{searchError}</p>}
          {results.length > 0 && (
            <ul className="place-list">
              {results.map((place) => (
                <li key={`${place.lat},${place.lon}`}>
                  <button onClick={() => pick(place)}>{place.name}</button>
                </li>
              ))}
            </ul>
          )}
          <div className="muted">Or click anywhere on the map.</div>
        </div>
      )}

      <label className="field">
        <span className="row-between">
          <span>Distance</span>
          <span className="strong">{formatDistance(settings.km, settings.units)}</span>
        </span>
        <input
          type="range"
          min={MIN_KM}
          max={MAX_KM}
          step={KM_STEP}
          value={settings.km}
          onChange={(event) => updateSettings({ km: Number(event.target.value) })}
        />
      </label>

      <label className="row-between">
        <span>How close is close enough?</span>
        <select value={settings.tolerance} onChange={(event) => updateSettings({ tolerance: Number(event.target.value) })}>
          {TOLERANCES.map((value) => (
            <option key={value} value={value}>
              ± {formatDistance(value, settings.units).replace('.0 ', ' ')}
            </option>
          ))}
        </select>
      </label>

      <div className="chips">
        <button
          className={`chip ${settings.avoidLights ? 'on' : ''}`}
          aria-pressed={settings.avoidLights}
          onClick={() => updateSettings({ avoidLights: !settings.avoidLights })}
        >
          {settings.avoidLights ? '✓ ' : ''}Avoid traffic lights
        </button>
        <button
          className={`chip ${settings.avoidMain ? 'on' : ''}`}
          aria-pressed={settings.avoidMain}
          onClick={() => updateSettings({ avoidMain: !settings.avoidMain })}
        >
          {settings.avoidMain ? '✓ ' : ''}Avoid main roads
        </button>
      </div>

      {error && <p className="error">{error}</p>}

      <button className="btn secondary full" onClick={openPreferences}>
        More preferences
      </button>
      <button className="btn primary full" onClick={generate} disabled={!start || loading}>
        {loading ? 'Finding loops…' : 'Generate loops'}
      </button>
      {!start && <p className="muted center">Choose a start point to generate loops.</p>}
      {loading && <p className="muted center">A new area can take up to a minute the first time. After that it is cached.</p>}
    </div>
  );
}

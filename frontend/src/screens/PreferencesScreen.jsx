import { formatPace } from '../units.js';

const ROUTE_COUNTS = [1, 2, 3, 4, 5, 6];
const PACES = [4, 4.5, 5, 5.5, 6, 6.5, 7, 8];

function Toggle({ label, help, on, onChange }) {
  return (
    <label className="toggle-row">
      <span>
        <span className="strong">{label}</span>
        <span className="muted block">{help}</span>
      </span>
      <input type="checkbox" checked={on} onChange={(event) => onChange(event.target.checked)} />
    </label>
  );
}

export default function PreferencesScreen({ settings, updateSettings, done }) {
  return (
    <div className="stack">
      <h1>Route preferences</h1>
      <Toggle
        label="Avoid traffic lights"
        help="Each light adds a penalty to the route cost."
        on={settings.avoidLights}
        onChange={(value) => updateSettings({ avoidLights: value })}
      />
      <Toggle
        label="Avoid main roads"
        help="Primary, secondary and trunk roads cost more."
        on={settings.avoidMain}
        onChange={(value) => updateSettings({ avoidMain: value })}
      />
      <label className="row-between">
        <span>Loops to show</span>
        <select value={settings.maxRoutes} onChange={(event) => updateSettings({ maxRoutes: Number(event.target.value) })}>
          {ROUTE_COUNTS.map((count) => (
            <option key={count}>{count}</option>
          ))}
        </select>
      </label>
      <label className="row-between">
        <span>Units</span>
        <select value={settings.units} onChange={(event) => updateSettings({ units: event.target.value })}>
          <option value="km">Kilometers</option>
          <option value="mi">Miles</option>
        </select>
      </label>
      <label className="row-between">
        <span>Pace</span>
        <select value={settings.pace} onChange={(event) => updateSettings({ pace: Number(event.target.value) })}>
          {PACES.map((pace) => (
            <option key={pace} value={pace}>
              {formatPace(pace)}
            </option>
          ))}
        </select>
      </label>
      <button className="btn primary full" onClick={done}>
        Done
      </button>
    </div>
  );
}

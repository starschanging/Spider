import { formatDistance } from '../units.js';

export default function SavedScreen({ saved, settings, shown, show, remove, goPlan }) {
  if (saved.length === 0) {
    return (
      <div className="stack">
        <h1>Saved routes</h1>
        <p className="muted">Routes you save show up here, so you can run them again.</p>
        <button className="btn primary full" onClick={goPlan}>
          Plan a loop
        </button>
      </div>
    );
  }

  return (
    <div className="stack">
      <h1>Saved routes</h1>
      <ul className="route-list">
        {saved.map((route) => (
          <li key={route.id} className="saved-item">
            <button
              className={`route-card ${shown?.id === route.id ? 'selected' : ''}`}
              aria-pressed={shown?.id === route.id}
              onClick={() => show(route)}
            >
              <span className="row-between">
                <span className="strong">{route.name}</span>
                <span className="distance">{formatDistance(route.km, settings.units)}</span>
              </span>
              <span className="muted">
                {route.lights} lights · from {route.startLabel || 'a map point'} · {new Date(route.savedAt).toLocaleDateString()}
              </span>
            </button>
            <button className="link danger" onClick={() => remove(route.id)} aria-label={`Delete ${route.name}`}>
              Delete
            </button>
          </li>
        ))}
      </ul>
    </div>
  );
}

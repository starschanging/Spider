import { formatDistance, formatTime } from '../units.js';

export default function ResultsScreen({ routes, selected, setSelected, settings, openDetails, back }) {
  if (routes.length === 0) {
    return (
      <div className="stack">
        <h1>No loops found</h1>
        <p className="muted">Try a different distance or a wider "close enough" range.</p>
        <button className="btn secondary full" onClick={back}>
          Change distance
        </button>
      </div>
    );
  }

  return (
    <div className="stack">
      <h1>
        {routes.length} {routes.length === 1 ? 'loop' : 'loops'} near {formatDistance(settings.km, settings.units)}
      </h1>
      <p className="muted">Best run first: fewest lights and main roads for the distance.</p>
      <ul className="route-list">
        {routes.map((route, index) => (
          <li key={route.name}>
            <button
              className={`route-card ${index === selected ? 'selected' : ''}`}
              aria-pressed={index === selected}
              onClick={() => setSelected(index)}
              onDoubleClick={() => openDetails(index)}
            >
              <span className="row-between">
                <span className="strong">
                  {index + 1}. {route.name}
                </span>
                <span className="distance">{formatDistance(route.km, settings.units)}</span>
              </span>
              <span className="muted">
                {route.lights} {route.lights === 1 ? 'light' : 'lights'} · {formatDistance(route.mainRoadKm, settings.units)} main road ·{' '}
                {formatTime(route.km, settings.pace)}
              </span>
            </button>
          </li>
        ))}
      </ul>
      <button className="btn primary full" onClick={() => openDetails(selected)}>
        View route details
      </button>
      <button className="btn secondary full" onClick={back}>
        Change distance
      </button>
    </div>
  );
}

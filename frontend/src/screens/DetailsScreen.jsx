import { formatDistance, formatPace, formatTime } from '../units.js';

export default function DetailsScreen({ route, settings, isSaved, save, back }) {
  const rows = [
    ['Distance', formatDistance(route.km, settings.units)],
    ['Estimated time', `${formatTime(route.km, settings.pace)} at ${formatPace(settings.pace)}`],
    ['Traffic lights', String(route.lights)],
    ['Main roads', formatDistance(route.mainRoadKm, settings.units)],
    ['Route cost', String(route.cost)],
  ];

  return (
    <div className="stack">
      <button className="link back" onClick={back}>
        ← Back to results
      </button>
      <h1>{route.name}</h1>
      <dl className="stats">
        {rows.map(([label, value]) => (
          <div key={label} className="row-between stat">
            <dt>{label}</dt>
            <dd>{value}</dd>
          </div>
        ))}
      </dl>
      <p className="muted">Cost is the length in meters plus a penalty for each traffic light and each meter on a main road. Lower is better.</p>
      <button className="btn primary full" onClick={save} disabled={isSaved}>
        {isSaved ? 'Saved ✓' : 'Save route'}
      </button>
    </div>
  );
}

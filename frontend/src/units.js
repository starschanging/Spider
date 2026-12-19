export const KM_PER_MILE = 1.609344;

export function formatDistance(km, units) {
  if (units === 'mi') {
    return `${(km / KM_PER_MILE).toFixed(1)} mi`;
  }
  return `${km.toFixed(1)} km`;
}

export function formatTime(km, paceMinutesPerKm) {
  const minutes = Math.round(km * paceMinutesPerKm);
  if (minutes < 60) {
    return `${minutes} min`;
  }
  return `${Math.floor(minutes / 60)} h ${minutes % 60} min`;
}

export function formatPace(paceMinutesPerKm) {
  const whole = Math.floor(paceMinutesPerKm);
  const seconds = Math.round((paceMinutesPerKm - whole) * 60);
  return `${whole}:${String(seconds).padStart(2, '0')} / km`;
}

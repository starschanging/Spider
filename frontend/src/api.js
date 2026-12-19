async function getJson(url) {
  const response = await fetch(url);
  const data = await response.json().catch(() => ({}));
  if (!response.ok) {
    throw new Error(data.error || `Request failed (${response.status})`);
  }
  return data;
}

export function searchAddress(query) {
  return getJson(`/api/geocode?q=${encodeURIComponent(query)}`);
}

export function findLoops(start, settings) {
  const params = new URLSearchParams({
    lat: start.lat,
    lon: start.lon,
    km: settings.km,
    tol: settings.tolerance,
    max: settings.maxRoutes,
    avoidLights: settings.avoidLights ? 1 : 0,
    avoidMain: settings.avoidMain ? 1 : 0,
  });
  return getJson(`/api/loops?${params}`);
}

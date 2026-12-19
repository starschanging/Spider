import { useEffect } from 'react';
import { CircleMarker, MapContainer, Polyline, TileLayer, Tooltip, useMap, useMapEvents } from 'react-leaflet';

const DEFAULT_CENTER = [40.7685, -73.9645];
const DEFAULT_ZOOM = 13;
const START_ZOOM = 15;
const FIT_PADDING = [40, 40];
const BLUE = '#1a73e8';
const GREY = '#80868b';

function ClickToPick({ enabled, onPick }) {
  useMapEvents({
    click(event) {
      if (enabled) {
        onPick(event.latlng.lat, event.latlng.lng);
      }
    },
  });
  return null;
}

function FollowView({ start, route }) {
  const map = useMap();
  useEffect(() => {
    if (route && route.coordinates.length > 1) {
      map.fitBounds(route.coordinates, { padding: FIT_PADDING });
    } else if (start) {
      map.setView([start.lat, start.lon], START_ZOOM);
    }
  }, [map, start, route]);
  return null;
}

export default function MapView({ start, routes, selected, onSelect, canPickStart, onPickStart }) {
  const selectedRoute = selected >= 0 ? routes[selected] : null;

  return (
    <MapContainer center={DEFAULT_CENTER} zoom={DEFAULT_ZOOM} className="map" zoomControl={false}>
      <TileLayer
        attribution='&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
        url="https://tile.openstreetmap.org/{z}/{x}/{y}.png"
      />
      <ClickToPick enabled={canPickStart} onPick={onPickStart} />
      <FollowView start={start} route={selectedRoute} />
      {routes.map((route, index) =>
        index === selected ? null : (
          <Polyline
            key={route.name}
            positions={route.coordinates}
            pathOptions={{ color: GREY, weight: 6, opacity: 0.6 }}
            eventHandlers={{ click: () => onSelect(index) }}
          />
        )
      )}
      {selectedRoute && (
        <>
          <Polyline positions={selectedRoute.coordinates} pathOptions={{ color: '#ffffff', weight: 11, opacity: 0.9 }} />
          <Polyline positions={selectedRoute.coordinates} pathOptions={{ color: BLUE, weight: 7 }} />
        </>
      )}
      {start && (
        <CircleMarker
          center={[start.lat, start.lon]}
          radius={9}
          pathOptions={{ color: '#ffffff', weight: 3, fillColor: BLUE, fillOpacity: 1 }}
        >
          <Tooltip direction="top" offset={[0, -8]}>
            Start and finish
          </Tooltip>
        </CircleMarker>
      )}
    </MapContainer>
  );
}

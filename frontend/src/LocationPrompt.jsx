import { useState } from 'react';

const LOCATION_TIMEOUT_MS = 10000;

export default function LocationPrompt({ onLocated, onDecline }) {
  const [status, setStatus] = useState('ask');

  const share = () => {
    if (!navigator.geolocation) {
      setStatus('unavailable');
      return;
    }
    setStatus('waiting');
    navigator.geolocation.getCurrentPosition(
      (position) => onLocated(position.coords.latitude, position.coords.longitude),
      () => setStatus('denied'),
      { enableHighAccuracy: true, timeout: LOCATION_TIMEOUT_MS }
    );
  };

  return (
    <div className="overlay" role="dialog" aria-modal="true" aria-labelledby="location-title">
      <div className="dialog">
        <div className="dialog-icon" aria-hidden="true">
          <svg width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
            <path d="M12 21s7-6.2 7-12a7 7 0 1 0-14 0c0 5.8 7 12 7 12z" />
            <circle cx="12" cy="9" r="2.5" />
          </svg>
        </div>
        <h2 id="location-title">Share your location with Run Route Finder?</h2>
        <p>Your loop starts and ends where you are. Your location is only used to find routes and is never saved.</p>
        {status === 'denied' && <p className="error">Location was blocked. You can type an address instead.</p>}
        {status === 'unavailable' && <p className="error">This browser can't share a location. Type an address instead.</p>}
        <div className="dialog-actions">
          <button className="btn secondary" onClick={onDecline}>
            Type an address
          </button>
          <button className="btn primary" onClick={share} disabled={status === 'waiting'}>
            {status === 'waiting' ? 'Finding you…' : 'Share location'}
          </button>
        </div>
      </div>
    </div>
  );
}

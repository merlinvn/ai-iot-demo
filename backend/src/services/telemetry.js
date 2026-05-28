const { upsertDevice, insertTelemetry } = require('../db/db');

function validatePayload(payload) {
    if (!payload || typeof payload !== 'object') return false;
    if (!payload.device_id || typeof payload.device_id !== 'string') return false;
    if (!payload.timestamp || typeof payload.timestamp !== 'number') return false;
    if (!payload.metrics || typeof payload.metrics !== 'object') return false;
    return true;
}

function processTelemetry(deviceId, timestamp, metrics, rssi) {
    upsertDevice(deviceId, 'online', timestamp);
    insertTelemetry(deviceId, timestamp, metrics);
    return { deviceId, timestamp, metrics, rssi };
}

module.exports = { validatePayload, processTelemetry };

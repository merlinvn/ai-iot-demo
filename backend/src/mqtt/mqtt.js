const mqtt = require('mqtt');
const { validatePayload, processTelemetry } = require('../services/telemetry');

const MQTT_BROKER_URL = process.env.MQTT_BROKER_URL || 'mqtt://localhost:1883';

let client;
let onTelemetry;
let onStatus;

function subscribe(onTelemetryCb, onStatusCb) {
    onTelemetry = onTelemetryCb;
    onStatus = onStatusCb;

    client = mqtt.connect(MQTT_BROKER_URL);

    client.on('connect', () => {
        console.log('[mqtt] connected to broker');
        client.subscribe('iot/devices/+/telemetry');
        client.subscribe('iot/devices/+/status');
    });

    client.on('message', (topic, message) => {
        try {
            const parts = topic.split('/');
            const deviceId = parts[2];
            const msgType = parts[3];
            const payload = JSON.parse(message.toString());

            if (msgType === 'telemetry' && validatePayload(payload)) {
                const result = processTelemetry(deviceId, payload.timestamp, payload.metrics, payload.rssi);
                if (onTelemetry) onTelemetry(result);
            } else if (msgType === 'status') {
                if (onStatus) onStatus({ deviceId, status: payload.status, lastSeen: payload.timestamp });
            }
        } catch (err) {
            console.error('[mqtt] parse error:', err.message);
        }
    });

    client.on('error', (err) => {
        console.error('[mqtt] error:', err.message);
    });
}

function stop() {
    if (client) client.end();
}

module.exports = { subscribe, stop };

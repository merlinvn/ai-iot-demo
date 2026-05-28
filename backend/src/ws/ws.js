const WebSocket = require('ws');

let wss;

function setup(server) {
    wss = new WebSocket.Server({ server });

    wss.on('connection', (ws) => {
        console.log('[ws] client connected');
        ws.on('close', () => console.log('[ws] client disconnected'));
    });
}

function broadcast(event, data) {
    if (!wss) return;
    const msg = JSON.stringify({ event, data });
    wss.clients.forEach(client => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(msg);
        }
    });
}

function broadcastTelemetryUpdate(payload) {
    broadcast('telemetry_update', payload);
}

function broadcastDeviceStatus(payload) {
    broadcast('device_status', payload);
}

module.exports = { setup, broadcastTelemetryUpdate, broadcastDeviceStatus };

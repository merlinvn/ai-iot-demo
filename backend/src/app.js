const express = require('express');
const http = require('http');
const path = require('path');
const fs = require('fs');
const cors = require('cors');

const { initDb } = require('./db/db');
const { setupRoutes } = require('./api/devices');
const { setup: wsSetup, broadcastTelemetryUpdate, broadcastDeviceStatus } = require('./ws/ws');
const { subscribe: mqttSubscribe } = require('./mqtt/mqtt');

const PORT = process.env.PORT || 3000;

const app = express();
app.use(cors());
const server = http.createServer(app);

// Initialize database
initDb();

// REST API
setupRoutes(app);

// WebSocket
wsSetup(server);

// MQTT ingestion
mqttSubscribe(
    (data) => {
        console.log('[telemetry]', data.deviceId, data.metrics);
        broadcastTelemetryUpdate(data);
    },
    (data) => {
        console.log('[status]', data.deviceId, data.status);
        broadcastDeviceStatus(data);
    }
);

// Static web dashboard
const webPath = path.join(__dirname, '../../web');
if (fs.existsSync(webPath)) {
    app.use(express.static(webPath));
}

// Start server
server.listen(PORT, () => {
    console.log(`[server] listening on port ${PORT}`);
});

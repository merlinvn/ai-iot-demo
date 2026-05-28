const { getDevices, getDevice, getTelemetry } = require('../db/db');

function setupRoutes(app) {
    app.get('/devices', (req, res) => {
        try {
            res.json(getDevices());
        } catch (err) {
            res.status(500).json({ error: err.message });
        }
    });

    app.get('/devices/:id', (req, res) => {
        try {
            const device = getDevice(req.params.id);
            if (!device) return res.status(404).json({ error: 'not found' });
            res.json(device);
        } catch (err) {
            res.status(500).json({ error: err.message });
        }
    });

    app.get('/devices/:id/telemetry', (req, res) => {
        try {
            const { from, to } = req.query;
            const data = getTelemetry(req.params.id,
                from ? parseInt(from) : null,
                to ? parseInt(to) : null);
            res.json(data);
        } catch (err) {
            res.status(500).json({ error: err.message });
        }
    });
}

module.exports = { setupRoutes };

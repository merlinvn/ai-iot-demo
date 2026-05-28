const Database = require('better-sqlite3');
const path = require('path');

const DB_PATH = process.env.DB_PATH || path.join(__dirname, '../../data/iot.db');

let db;

function initDb() {
    db = new Database(DB_PATH);
    db.pragma('journal_mode = WAL');

    db.exec(`
        CREATE TABLE IF NOT EXISTS devices (
            device_id TEXT PRIMARY KEY,
            last_seen INTEGER,
            status TEXT
        );
        CREATE TABLE IF NOT EXISTS telemetry (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            device_id TEXT,
            ts INTEGER,
            metric TEXT,
            value REAL
        );
    `);

    return db;
}

function getDb() {
    if (!db) throw new Error('DB not initialized');
    return db;
}

function upsertDevice(deviceId, status, lastSeen) {
    const stmt = getDb().prepare(`
        INSERT INTO devices (device_id, last_seen, status)
        VALUES (?, ?, ?)
        ON CONFLICT(device_id) DO UPDATE SET
            last_seen = excluded.last_seen,
            status = excluded.status
    `);
    stmt.run(deviceId, lastSeen, status);
}

function insertTelemetry(deviceId, ts, metrics) {
    const stmt = getDb().prepare(`
        INSERT INTO telemetry (device_id, ts, metric, value)
        VALUES (?, ?, ?, ?)
    `);

    const insertMany = getDb().transaction((entries) => {
        for (const [metric, value] of Object.entries(entries)) {
            stmt.run(deviceId, ts, metric, value);
        }
    });

    insertMany(metrics);
}

function getDevices() {
    return getDb().prepare('SELECT * FROM devices ORDER BY last_seen DESC').all();
}

function getDevice(id) {
    return getDb().prepare('SELECT * FROM devices WHERE device_id = ?').get(id);
}

function getTelemetry(deviceId, from, to) {
    let query = 'SELECT * FROM telemetry WHERE device_id = ?';
    const params = [deviceId];

    if (from) {
        query += ' AND ts >= ?';
        params.push(from);
    }
    if (to) {
        query += ' AND ts <= ?';
        params.push(to);
    }

    query += ' ORDER BY ts ASC';
    return getDb().prepare(query).all(...params);
}

module.exports = { initDb, getDb, upsertDevice, insertTelemetry, getDevices, getDevice, getTelemetry };

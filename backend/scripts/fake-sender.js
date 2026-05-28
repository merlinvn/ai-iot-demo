const mqtt = require('mqtt');

const MQTT_BROKER_URL = process.env.MQTT_BROKER_URL || 'mqtt://localhost:1883';
const DEVICE_ID = process.env.DEVICE_ID || 'c6-001';

const client = mqtt.connect(MQTT_BROKER_URL);

client.on('connect', () => {
    console.log('[fake-sender] connected to broker');

    // Send fake telemetry every 5 seconds
    setInterval(() => {
        const payload = {
            device_id: DEVICE_ID,
            timestamp: Math.floor(Date.now() / 1000),
            metrics: {
                temperature: 20 + Math.random() * 10,
                humidity: 40 + Math.random() * 30,
                pressure: 1000 + Math.random() * 20
            },
            rssi: -50 - Math.random() * 30
        };

        client.publish('iot/devices/' + DEVICE_ID + '/telemetry', JSON.stringify(payload));
        console.log('[fake-sender] sent:', payload.metrics);
    }, 5000);

    // Send status update
    client.publish('iot/devices/' + DEVICE_ID + '/status', JSON.stringify({
        device_id: DEVICE_ID,
        status: 'online',
        timestamp: Math.floor(Date.now() / 1000)
    }));
    console.log('[fake-sender] status update sent');
});

client.on('error', (err) => {
    console.error('[fake-sender] error:', err.message);
});

process.on('SIGINT', () => {
    console.log('\n[fake-sender] shutting down');
    client.end();
    process.exit(0);
});

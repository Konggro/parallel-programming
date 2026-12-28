const { createDistributedServer } = require("./commonServer");

createDistributedServer({
    serverName: "Server A",
    port: 8001,
    peerName: "Server B",
    peerUrl: "http://localhost:8002"
});

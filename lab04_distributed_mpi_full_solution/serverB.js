const { createDistributedServer } = require("./commonServer");

createDistributedServer({
    serverName: "Server B",
    port: 8002,
    peerName: "Server A",
    peerUrl: "http://localhost:8001"
});

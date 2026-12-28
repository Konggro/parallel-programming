const express = require("express");
const http = require("http");
const { Server } = require("socket.io");
const { io: ClientIO } = require("socket.io-client");

function createDistributedServer(config) {
    const {
        serverName,
        port,
        peerName,
        peerUrl
    } = config;

    const app = express();
    const httpServer = http.createServer(app);

    const io = new Server(httpServer, {
        cors: {
            origin: "*"
        }
    });

    const clients = new Map();
    let peerSocket = null;
    let peerConnected = false;

    app.get("/", (req, res) => {
        res.send(`${serverName} ажиллаж байна. Холбогдсон клиентүүд: ${clients.size}`);
    });

    app.get("/status", (req, res) => {
        res.json({
            server: serverName,
            port,
            localClients: Array.from(clients.values()),
            localClientCount: clients.size,
            peerName,
            peerConnected
        });
    });

    function broadcastLocal(event, data) {
        io.emit(event, data);
    }

    function connectToPeer() {
        peerSocket = ClientIO(peerUrl, {
            reconnection: true,
            reconnectionAttempts: Infinity,
            reconnectionDelay: 1000
        });

        peerSocket.on("connect", () => {
            peerConnected = true;
            console.log(`[${serverName}] ${peerName}-тэй холбогдлоо: ${peerUrl}`);

            peerSocket.emit("server-hello", {
                from: serverName
            });
        });

        peerSocket.on("disconnect", () => {
            peerConnected = false;
            console.log(`[${serverName}] ${peerName} салсан. Энэ сервер өөрийн клиентүүддээ үргэлжлүүлэн үйлчилнэ.`);
        });

        peerSocket.on("server-message", (data) => {
            if (data.originServer !== serverName) {
                console.log(`[${serverName}] ${peerName}-ээс message ирлээ: ${data.message}`);
                broadcastLocal("chat-message", data);
            }
        });
    }

    io.on("connection", (socket) => {
        const isPeerServer = socket.handshake.query && socket.handshake.query.server === "true";

        console.log(`[${serverName}] Шинэ холболт: ${socket.id}`);

        socket.on("register-client", (data) => {
            const clientInfo = {
                socketId: socket.id,
                clientId: data.clientId,
                server: serverName
            };

            clients.set(socket.id, clientInfo);

            console.log(`[${serverName}] Client ${data.clientId} холбогдлоо.`);

            socket.emit("registered", {
                message: `Client ${data.clientId} ${serverName}-д амжилттай холбогдлоо.`,
                server: serverName
            });

            broadcastLocal("client-list", {
                server: serverName,
                clients: Array.from(clients.values())
            });
        });

        socket.on("client-message", (data) => {
            const packet = {
                fromClient: data.clientId,
                message: data.message,
                originServer: serverName,
                time: new Date().toISOString()
            };

            console.log(`[${serverName}] Client ${data.clientId}: ${data.message}`);

            broadcastLocal("chat-message", packet);

            if (peerConnected && peerSocket) {
                peerSocket.emit("server-message", packet);
            } else {
                console.log(`[${serverName}] Peer server унтарсан тул зөвхөн local клиентүүдэд дамжууллаа.`);
            }
        });

        socket.on("server-message", (data) => {
            if (data.originServer !== serverName) {
                console.log(`[${serverName}] Нөгөө серверээс message авлаа: ${data.message}`);
                broadcastLocal("chat-message", data);
            }
        });

        socket.on("server-hello", (data) => {
            console.log(`[${serverName}] Server hello received from ${data.from}`);
        });

        socket.on("disconnect", () => {
            if (clients.has(socket.id)) {
                const client = clients.get(socket.id);
                console.log(`[${serverName}] Client ${client.clientId} саллаа.`);
                clients.delete(socket.id);
            } else {
                console.log(`[${serverName}] Холболт саллаа: ${socket.id}`);
            }

            broadcastLocal("client-list", {
                server: serverName,
                clients: Array.from(clients.values())
            });
        });
    });

    httpServer.listen(port, () => {
        console.log(`[${serverName}] ${port} порт дээр ажиллаж байна.`);
        console.log(`[${serverName}] Peer server: ${peerName} -> ${peerUrl}`);
    });

    connectToPeer();
}

module.exports = {
    createDistributedServer
};

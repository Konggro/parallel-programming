const { io } = require("socket.io-client");
const readline = require("readline");

const clientId = Number(process.argv[2] || 1);

const SERVER_A = "http://localhost:8001";
const SERVER_B = "http://localhost:8002";

function chooseServer(id) {
    // Даалгаврын шаардлагын дагуу:
    // тэгш дугаартай клиент -> Server A
    // сондгой дугаартай клиент -> Server B
    if (id % 2 === 0) {
        return SERVER_A;
    }
    return SERVER_B;
}

let currentServer = chooseServer(clientId);

console.log(`Client ${clientId} эхэллээ.`);
console.log(`Load balancing сонголт: ${currentServer}`);

let socket = null;

function connect(serverUrl) {
    socket = io(serverUrl, {
        reconnection: true,
        reconnectionAttempts: 3,
        reconnectionDelay: 1000,
        timeout: 2000
    });

    socket.on("connect", () => {
        currentServer = serverUrl;

        console.log(`Client ${clientId} ${serverUrl}-д холбогдлоо.`);

        socket.emit("register-client", {
            clientId
        });
    });

    socket.on("registered", (data) => {
        console.log(data.message);
    });

    socket.on("chat-message", (data) => {
        console.log(`\n[${data.originServer}] Client ${data.fromClient}: ${data.message}`);
        rl.prompt();
    });

    socket.on("client-list", (data) => {
        console.log(`\n${data.server} client count = ${data.clients.length}`);
        rl.prompt();
    });

    socket.on("connect_error", () => {
        console.log(`${serverUrl} сервертэй холбогдож чадсангүй.`);

        // Fault tolerance:
        // Server A унтарсан бол шинэ хүсэлтийг Server B рүү чиглүүлнэ.
        if (serverUrl === SERVER_A) {
            console.log("Server A унтарсан гэж үзээд Server B рүү шилжиж байна...");
            socket.close();
            connect(SERVER_B);
        }
    });

    socket.on("disconnect", () => {
        console.log(`${serverUrl}-ээс саллаа.`);

        if (serverUrl === SERVER_A) {
            console.log("Server A салсан тул Server B рүү шилжиж байна...");
            socket.close();
            connect(SERVER_B);
        }
    });
}

connect(currentServer);

const rl = readline.createInterface({
    input: process.stdin,
    output: process.stdout,
    prompt: "message> "
});

rl.prompt();

rl.on("line", (line) => {
    const message = line.trim();

    if (message.length === 0) {
        rl.prompt();
        return;
    }

    if (message === "exit") {
        socket.close();
        process.exit(0);
    }

    socket.emit("client-message", {
        clientId,
        message
    });

    rl.prompt();
});

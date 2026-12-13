"use strict";

const { execFile } = require("node:child_process");
const { readFile } = require("node:fs/promises");
const { createServer } = require("node:http");
const path = require("node:path");
const { promisify } = require("node:util");

const runFile = promisify(execFile);
const experimentDir = path.resolve(__dirname, "..");
const executable = process.platform === "win32" ? "transit_cli.exe" : "transit_cli";
const program = path.join(experimentDir, "build", executable);
const host = "127.0.0.1";
const port = Number(process.env.TRANSIT_PORT || 8080);
const staticFiles = {
    "/index.html": "text/html",
    "/styles.css": "text/css",
    "/app.js": "text/javascript",
    "/demo-data.js": "text/javascript"
};

function send(response, status, contentType, body) {
    response.writeHead(status, { "Content-Type": `${contentType}; charset=utf-8` });
    response.end(body);
}

async function runTransit(action, args = []) {
    const { stdout } = await runFile(program, [action, ...args], {
        cwd: experimentDir,
        encoding: "utf8"
    });
    return stdout.trimEnd().split(/\r?\n/);
}

async function handleRequest(request, response) {
    const { pathname, searchParams } = new URL(request.url, `http://${host}`);
    if (request.method !== "GET") {
        return send(response, 405, "text/plain", "仅支持 GET 请求。");
    }
    if (pathname === "/") {
        response.writeHead(302, { Location: "/index.html?data=live" });
        return response.end();
    }
    if (Object.hasOwn(staticFiles, pathname)) {
        const contents = await readFile(path.join(__dirname, pathname.slice(1)));
        return send(response, 200, staticFiles[pathname], contents);
    }

    let result;
    if (pathname === "/api/cities") {
        const names = await runTransit("cities");
        result = { cities: names.map((name, id) => ({ id, name })) };
    } else if (pathname === "/api/shortest-path" || pathname === "/api/connectivity") {
        const args = ["startId", "endId", "modeMask"].map(name => searchParams.get(name));
        if (args.some(value => !/^\d{1,9}$/.test(value))) {
            return send(response, 400, "text/plain", "请提供城市编号与交通方式掩码。");
        }

        // Node 只转发参数和整理响应，图的查询全部交给 C++。
        const [firstLine, detail] = await runTransit(pathname.slice("/api/".length), args);
        if (pathname === "/api/connectivity") {
            result = { connected: firstLine === "1" };
        } else if (firstLine === "-1") {
            result = { success: false, errorMessage: detail };
        } else {
            result = { success: true, totalCost: Number(firstLine), routeText: detail };
        }
    } else {
        return send(response, 404, "text/plain", "页面或接口不存在。");
    }
    send(response, 200, "application/json", JSON.stringify(result));
}

createServer((request, response) => {
    handleRequest(request, response).catch(error => {
        console.error(error.message);
        send(response, 500, "text/plain", "无法读取数据或运行 C++ 查询程序。");
    });
}).listen(port, host, () => {
    console.log(`城际交通 http://${host}:${port}`);
});

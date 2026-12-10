"use strict";

const planner = document.querySelector("#planner-form");
const startCity = document.querySelector("#start-city");
const endCity = document.querySelector("#end-city");
const swapCities = document.querySelector("#swap-cities");
const transportModes = document.querySelector("#transport-modes");
const queryRoute = document.querySelector("#query-route");
const checkConnection = document.querySelector("#check-connection");
const formMessage = document.querySelector("#form-message");
const result = document.querySelector("#result");
const emptyResult = result.firstElementChild;
const currency = new Intl.NumberFormat("zh-CN");
const live = new URLSearchParams(location.search).get("data") === "live";
let activeRequest;

async function fetchJson(path, signal) {
    let response;
    try {
        response = await fetch(path, { signal, headers: { Accept: "application/json" } });
    } catch (error) {
        if (signal?.aborted) {
            throw error;
        }
        throw new Error("无法连接交通服务，请检查服务是否已启动。");
    }
    if (!response.ok) {
        throw new Error(`交通服务请求失败（HTTP ${response.status}）。`);
    }
    try {
        return await response.json();
    } catch {
        throw new Error("交通服务返回了无法读取的数据。");
    }
}

async function requestResult(action, query, signal) {
    if (live) {
        return fetchJson(`/api/${action}?${new URLSearchParams(query)}`, signal);
    }

    // The preview only looks up results computed by the C++ modules.
    const route = demoData.routes[query.startId][query.endId][query.modeMask - 1];
    if (action === "connectivity") {
        return { connected: route !== null };
    }
    if (route === null) {
        return { success: false, errorMessage: "没有符合筛选条件的可达路线。" };
    }
    return { success: true, totalCost: route[0], routeText: route[1] };
}

function setFormMessage(message = "") {
    formMessage.textContent = message;
    formMessage.hidden = message === "";
}

function setActionsDisabled(disabled) {
    queryRoute.disabled = disabled;
    checkConnection.disabled = disabled;
}

function clearResult() {
    if (activeRequest) {
        activeRequest.abort();
        activeRequest = undefined;
        setActionsDisabled(false);
    }
    setFormMessage();
    result.replaceChildren(emptyResult);
}

function showSummary(label, title, tone = "success") {
    const summary = document.createElement("div");
    summary.className = "summary";
    summary.dataset.tone = tone;
    const caption = document.createElement("span");
    caption.textContent = label;
    const heading = document.createElement("strong");
    heading.textContent = title;
    summary.append(caption, heading);
    result.replaceChildren(summary);
}

function showDetail(text, className = "result-detail") {
    const paragraph = document.createElement("p");
    paragraph.className = className;
    paragraph.textContent = text;
    result.append(paragraph);
}

function showRoute(routeText) {
    const route = routeText.split(/ --(公路|铁路|航空)（([0-9]+)元）--> /u);
    showDetail("行进路线", "route-caption");
    if (route.length === 1 && routeText.includes("-->")) {
        showDetail(routeText, "route-text");
        return;
    }

    const timeline = document.createElement("ol");
    timeline.className = "route";
    for (let i = 0; i < route.length; i += 3) {
        const stop = document.createElement("li");
        stop.textContent = route[i];
        if (i + 3 < route.length) {
            const leg = document.createElement("small");
            leg.textContent = `${route[i + 1]} · ${currency.format(Number(route[i + 2]))} 元`;
            stop.append(leg);
        }
        timeline.append(stop);
    }
    result.append(timeline);
}

async function runQuery(action) {
    setFormMessage();
    const modeMask = new FormData(planner).getAll("mode")
        .reduce((mask, value) => mask | Number(value), 0);
    if (modeMask === 0) {
        setFormMessage("请至少选择一种交通方式。");
        planner.querySelector("[name=mode]").focus();
        return;
    }

    const query = { startId: startCity.value, endId: endCity.value, modeMask };
    const pair = `${startCity.selectedOptions[0].text} → ${endCity.selectedOptions[0].text}`;
    const request = new AbortController();
    activeRequest = request;
    setActionsDisabled(true);
    showSummary(pair, "正在查询…", "quiet");
    try {
        const data = await requestResult(action, query, request.signal);
        if (request.signal.aborted) {
            return;
        }
        if (action === "connectivity" && typeof data?.connected === "boolean") {
            showSummary(pair, data.connected ? "可达" : "不可达", data.connected ? "success" : "warning");
            showDetail(data.connected ? "所选方式可以到达目的地。" : "所选方式无法到达目的地。");
        } else if (action === "shortest-path" && data?.success === false) {
            showSummary(pair, "未找到路线", "warning");
            showDetail(typeof data.errorMessage === "string" ? data.errorMessage : "没有符合条件的路线。");
        } else if (action === "shortest-path" && data?.success === true &&
                   Number.isSafeInteger(data.totalCost) && data.totalCost >= 0 &&
                   typeof data.routeText === "string" && data.routeText.trim()) {
            showSummary("最低总费用", `${currency.format(data.totalCost)} 元`);
            showRoute(data.routeText);
        } else {
            throw new Error("交通服务返回了不完整的查询结果。");
        }
    } catch (error) {
        if (!request.signal.aborted) {
            showSummary(pair, "查询失败", "warning");
            showDetail(error.message);
        }
    } finally {
        if (activeRequest === request) {
            activeRequest = undefined;
            setActionsDisabled(false);
        }
    }
}

async function loadCities() {
    startCity.disabled = true;
    endCity.disabled = true;
    swapCities.disabled = true;
    if (live) {
        document.querySelector("#data-label").textContent = "实时服务";
        document.querySelector(".brand").href = "./index.html?data=live";
    }
    try {
        const cities = live ? (await fetchJson("/api/cities"))?.cities : demoData.cities;
        if (!Array.isArray(cities) || !cities.length || cities.some(city =>
            !Number.isSafeInteger(city?.id) || city.id < 0 || typeof city.name !== "string" || !city.name.trim()
        )) {
            throw new Error("没有可用的城市数据。");
        }
        for (const city of cities) {
            startCity.add(new Option(city.name, city.id));
            endCity.add(new Option(city.name, city.id));
        }
        endCity.selectedIndex = cities.length - 1;
        startCity.disabled = false;
        endCity.disabled = false;
        swapCities.disabled = false;
        transportModes.disabled = false;
        setActionsDisabled(false);
    } catch (error) {
        showSummary("城市列表", "加载失败", "warning");
        showDetail(error.message);
    }
}

planner.addEventListener("submit", event => {
    event.preventDefault();
    if (!queryRoute.disabled) {
        runQuery("shortest-path");
    }
});
planner.addEventListener("change", clearResult);
checkConnection.addEventListener("click", () => runQuery("connectivity"));
swapCities.addEventListener("click", () => {
    [startCity.value, endCity.value] = [endCity.value, startCity.value];
    clearResult();
});

loadCities();

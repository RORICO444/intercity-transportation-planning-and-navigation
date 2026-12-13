"use strict";

const planner = document.querySelector("#planner-form");
const startCity = document.querySelector("#start-city");
const endCity = document.querySelector("#end-city");
const swapCities = document.querySelector("#swap-cities");
const queryRoute = document.querySelector("#query-route");
const checkConnection = document.querySelector("#check-connection");
const formMessage = document.querySelector("#form-message");
const result = document.querySelector("#result");
const emptyResult = result.firstElementChild;
const currency = new Intl.NumberFormat("zh-CN");
const useLiveService = new URLSearchParams(location.search).get("data") === "live";

async function fetchJson(path) {
    const response = await fetch(path);
    if (!response.ok) {
        throw new Error(`交通服务请求失败（HTTP ${response.status}）。`);
    }
    return response.json();
}

function getQueryResult(action, startId, endId, modeMask) {
    if (useLiveService) {
        const params = new URLSearchParams({ startId, endId, modeMask });
        return fetchJson(`/api/${action}?${params}`);
    }

    // 示例模式直接查阅 C++ 预先计算的结果，掩码从 1 开始。
    const route = demoData.routes[startId][endId][modeMask - 1];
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

function setPlannerDisabled(disabled) {
    for (const control of planner.elements) {
        control.disabled = disabled;
    }
}

function clearResult() {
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
    // C++ 的路线文本按「城市、方式、费用、下一站」的顺序拆分。
    const routeParts = routeText.split(/ --(公路|铁路|航空)（([0-9]+)元）--> /u);
    showDetail("行进路线", "route-caption");
    if (routeParts.length === 1 && routeText.includes("-->")) {
        showDetail(routeText, "route-text");
        return;
    }

    const timeline = document.createElement("ol");
    timeline.className = "route";
    for (let i = 0; i < routeParts.length; i += 3) {
        const stop = document.createElement("li");
        stop.textContent = routeParts[i];
        if (i + 3 < routeParts.length) {
            const leg = document.createElement("small");
            const mode = routeParts[i + 1];
            const cost = Number(routeParts[i + 2]);
            leg.textContent = `${mode} · ${currency.format(cost)} 元`;
            stop.append(leg);
        }
        timeline.append(stop);
    }
    result.append(timeline);
}

async function runQuery(action) {
    setFormMessage();
    // 公路、铁路、航空分别占一位，多选时按位或合并。
    let modeMask = 0;
    for (const mode of new FormData(planner).getAll("mode")) {
        modeMask |= Number(mode);
    }
    if (modeMask === 0) {
        setFormMessage("请至少选择一种交通方式。");
        planner.querySelector("[name=mode]").focus();
        return;
    }

    const cityPair = `${startCity.selectedOptions[0].text} → ${endCity.selectedOptions[0].text}`;
    setPlannerDisabled(true);
    showSummary(cityPair, "正在查询…", "quiet");
    try {
        const data = await getQueryResult(action, startCity.value, endCity.value, modeMask);
        if (action === "connectivity") {
            showSummary(cityPair, data.connected ? "可达" : "不可达", data.connected ? "success" : "warning");
            showDetail(data.connected ? "所选方式可以到达目的地。" : "所选方式无法到达目的地。");
        } else if (data.success) {
            showSummary("最低总费用", `${currency.format(data.totalCost)} 元`);
            showRoute(data.routeText);
        } else {
            showSummary(cityPair, "未找到路线", "warning");
            showDetail(data.errorMessage);
        }
    } catch {
        showSummary(cityPair, "查询失败", "warning");
        showDetail("请检查交通服务后重试。");
    } finally {
        setPlannerDisabled(false);
    }
}

async function loadCities() {
    setPlannerDisabled(true);
    if (useLiveService) {
        document.querySelector("#data-label").textContent = "实时服务";
        document.querySelector(".brand").href = "./index.html?data=live";
    }
    try {
        const cities = useLiveService ? (await fetchJson("/api/cities")).cities : demoData.cities;
        if (cities.length === 0) {
            throw new Error("没有可用的城市数据。");
        }
        for (const city of cities) {
            startCity.add(new Option(city.name, city.id));
            endCity.add(new Option(city.name, city.id));
        }
        endCity.selectedIndex = cities.length - 1;
        setPlannerDisabled(false);
    } catch {
        showSummary("城市列表", "加载失败", "warning");
        showDetail("请检查交通服务是否提供城市列表。");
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

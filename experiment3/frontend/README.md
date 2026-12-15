# 城际交通前端

直接用浏览器打开 `index.html` 即可查看示例。无需安装依赖或启动服务器。页面使用 HTML、CSS 和原生 JavaScript，支持起终点选择和交换、公路／铁路／航空多选、最省钱查询和连通性判断。

示例包含北京、济南、南京、上海四个城市。静态结果由 C++ 的 `shortestPath` 计算，并逐项与 Issue #5 的 `isConnected` 比对。价格和线路用于演示。

## 用仓库数据运行

安装 Node.js 18 或更新版本，并确保终端可以运行 `g++`。在仓库根目录用 PowerShell 执行：

```powershell
New-Item -ItemType Directory -Force experiment3/build | Out-Null
g++ -std=c++11 -Wall -Wextra -I experiment3 `
    experiment3/frontend/transit_cli.cpp experiment3/file_io.cpp experiment3/graph.cpp `
    experiment3/dijkstra.cpp experiment3/shortest_path.cpp experiment3/path.cpp experiment3/min_heap.cpp `
    experiment3/connectivity.cpp -o experiment3/build/transit_cli.exe
node experiment3/frontend/server.js
```

打开 `http://127.0.0.1:8080/`，页面会显示「实时服务」。按 Ctrl+C 停止服务。若端口被占用，可先设置 `$env:TRANSIT_PORT = '8081'`。

演示可选择北京 → 广州并勾选全部方式，查询最低费用和分段路线。再切换到哈尔滨 → 北京，检查不可达提示。

## A/B 模块对接

- A 的 `loadGraph` 读取 `experiment3/data/cities.txt` 和 `edges.txt`。下拉框使用 `getCityName` 和图中的城市编号。
- B 的 `shortestPath` 接收图、起点、终点和 `modeMask`，返回总费用、路线文本或失败原因。「判断连通」用相同参数调用 D 的 `isConnected`。
- `transit_cli.cpp` 串联这些接口，`server.js` 用 Node.js 自带模块提供页面和 HTTP 接口，无需安装 npm 包。

页面和以下接口由同一 HTTP 服务提供。直接打开本地 `index.html` 仍可查看示例。

| GET 接口 | 参数 | JSON 响应 |
| --- | --- | --- |
| `/api/cities` | 无 | `{"cities":[{"id":0,"name":"北京"},{"id":1,"name":"上海"}]}` |
| `/api/shortest-path` | `startId`, `endId`, `modeMask` | 成功时返回 `{"success":true,"totalCost":110,"routeText":"北京 --公路（110元）--> 上海"}`。无路线时返回 `{"success":false,"errorMessage":"没有符合筛选条件的可达路线"}` |
| `/api/connectivity` | `startId`, `endId`, `modeMask` | `{"connected":true}` 或 `{"connected":false}` |

城市编号使用图模块返回的编号。交通方式位值与 `dijkstra.h` 一致，公路 `1`、铁路 `2`、航空 `4`，多选按位或。例如公路和铁路组合为 `3`，全选为 `7`。服务端应以 UTF-8 返回 JSON，并在响应体中表达正常的无路线或不可达结果。

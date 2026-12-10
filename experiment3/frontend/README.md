# 城际交通前端

直接用浏览器打开 `index.html` 即可查看示例。无需安装依赖或启动服务器。页面使用 HTML、CSS 和原生 JavaScript，支持起终点选择和交换、公路／铁路／航空多选、最省钱查询和连通性判断。

示例包含北京、济南、南京、上海四个城市。静态结果由 C++ 的 `shortestPath` 计算，并逐项与 Issue #5 的 `isConnected` 比对。价格和线路用于演示。

## 接入 C++ 服务

由同一 HTTP 服务提供静态文件与以下接口，访问 `index.html?data=live` 切换到实时服务。接口是本次前端定义的对接约定，供 #8 联调。

| GET 接口 | 参数 | JSON 响应 |
| --- | --- | --- |
| `/api/cities` | 无 | `{"cities":[{"id":0,"name":"北京"},{"id":1,"name":"上海"}]}` |
| `/api/shortest-path` | `startId`, `endId`, `modeMask` | 成功时返回 `{"success":true,"totalCost":110,"routeText":"北京 --公路（110元）--> 上海"}`。无路线时返回 `{"success":false,"errorMessage":"没有符合筛选条件的可达路线"}` |
| `/api/connectivity` | `startId`, `endId`, `modeMask` | `{"connected":true}` 或 `{"connected":false}` |

城市编号使用图模块返回的编号。交通方式位值与 `dijkstra.h` 一致，公路 `1`、铁路 `2`、航空 `4`，多选按位或。例如公路和铁路组合为 `3`，全选为 `7`。服务端应以 UTF-8 返回 JSON，并在响应体中表达正常的无路线或不可达结果。

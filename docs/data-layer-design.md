# 实验三 数据层（成员 A）设计与接口说明

对应 issue：#9 图结构（三方式边权）、#10 数据文件读写与校验、#11 自定义哈希表（城市名↔编号）、#12 城市列表对接
负责人：李为源　分支：`feat/BaseDataStruct`

---

## 一、结论摘要

| 项 | 结论 |
|---|---|
| 权值 | 三种指标（费用/时间/距离）× 三种方式（公路/铁路/航空），**当前使用哪种由 `Graph::setActiveMetric` 选择**，上层代码不用改 |
| 方式 | 结构上三种方式都留好，**当前数据只填公路**，后续加铁路/航空只改数据文件，不改代码 |
| 文件读取 | 我实现解析与校验（`initGraphFromFile`），返回带行号的错误；数据文件由我做 |
| 前端 | 不负责。只提供 `getCityId` / `getCityName` / `listAllCityNames` 三个取数接口 |
| 接口来源 | 以 B（dijkstra）、C（path）**已提交的代码为准**，我的头文件按他们的调用签名实现 |

---

## 二、新增文件

```text
experiment3/
├── types.h                    公共类型：INF、TransportMode、WeightMetric、PreInfo
├── city_hash_table.h/.cpp     自实现哈希表（城市名 → 编号）
├── graph.h/.cpp               Graph：三方式 × 三指标的邻接矩阵
├── file_io.h/.cpp             initGraphFromFile / saveGraphToFile + 校验
├── data/cities.txt            22 个城市
├── data/edges.txt             60 条有向公路路线
└── tests/data_layer_self_test.cpp   自测程序（1119 项断言）
```

`dijkstra.*` 与 `path.*` 属于 B、C，我没有改动任何一个字符。

---

## 三、与队友代码的对接核对结果

我逐行看了 `dijkstra.h/.cpp`、`path.h/.cpp` 实际调用的成员，据此定头文件签名。核对结论：**接口全部对得上，只有一处我按他们的写法改了设计**。

| 他们调用 | 我的实现 | 结果 |
|---|---|---|
| `graph.getCityCount()` | `int getCityCount() const` | 一致 |
| `graph.getCost(from, to, mode)` | `int getCost(int, int, TransportMode) const` | 一致 |
| `graph.getCityName(cityId)`（path.cpp:116、125，按**返回值**用） | `std::string getCityName(int) const` | **已改**：原计划是 `bool getCityName(int, std::string&)`，按他们的调用改成返回值版本 |
| `PreInfo{ preVex, transportMode }` | `types.h` 中同名字段 | 一致 |
| `TransportMode::ROAD/RAILWAY/AIR/NONE` | `types.h` 中同名枚举 | 一致 |
| `INF`（`cost < INF` 判可达，`:133` 做溢出保护） | `types.h` 中 `const int INF = 0x3f3f3f3f` | 一致 |
| `graph.getCityId(name)` | `int getCityId(const std::string&) const`，未找到返回 `-1` | 一致（他们暂未用，主程序会用） |

需要队友知道的三点：

1. **`getCost` 现在返回的是"当前指标"下的权值**。默认指标是费用，所以 B 的 Dijkstra 一行都不用改；将来切到时间规划，只要在进入算法前调一次 `graph.setActiveMetric(WeightMetric::TIME)`。
2. **方式掩码由 B 自己定义**（`dijkstra.h` 里的 `ROAD_MODE_MASK` 等），我没有在 `Graph` 里再提供一套掩码接口，避免两份常量并存。
3. **不要再写第二份文件解析**。分工文档 `experiment3-division-plan.md` 第 128 行把 `file_io` 和 `data/routes.txt` 划给了成员 D，与 issue #10 冲突；现按 #10 执行——解析校验归我，D 只负责调用 `initGraphFromFile` 和准备/扩充数据。建议把分工文档这一行同步改掉。

---

## 四、接口契约

### 4.1 公共类型 `types.h`

```cpp
const int INF = 0x3f3f3f3f;      // 边不存在
const int MODE_COUNT = 3;
const int METRIC_COUNT = 3;

enum class TransportMode { ROAD, RAILWAY, AIR, NONE };
enum class WeightMetric { COST, TIME, DISTANCE };

struct PreInfo { int preVex; TransportMode transportMode; };
```

### 4.2 `Graph`

| 用途 | 签名 |
|---|---|
| 建城市（幂等） | `int addCity(const std::string&)` —— 返回编号，重名返回已有编号 |
| 加边 | `bool addRoute(int from, int to, TransportMode, int cost)` |
| 加边（指定指标） | `bool addRouteByMetric(int from, int to, TransportMode, WeightMetric, int value)` |
| 删边 | `bool removeRoute(int from, int to, TransportMode)` |
| 规模与校验 | `getCityCount()`、`isValidCity(int)` |
| 名字映射 | `getCityId(const std::string&) const`（-1 表示没有）、`std::string getCityName(int) const`（非法返回空串） |
| 取权值 | `getWeight(from, to, mode, metric) const`、`getCost(from, to, mode) const`（当前指标） |
| 当前指标 | `setActiveMetric(WeightMetric)`、`getActiveMetric()` |
| 城市列表 | `int listAllCityNames(std::string* out, int capacity) const` |

`listAllCityNames` 语义：按编号升序、返回实际写入个数、容量不足只写 `capacity` 个、传 `nullptr` 返回 0。

### 4.3 文件读写

```cpp
struct LoadResult { bool ok; int errorLine; std::string message; };

LoadResult initGraphFromFile(const std::string& citiesFile,
                             const std::string& edgesFile,
                             Graph& graph);

bool saveGraphToFile(const std::string& citiesFile,
                     const std::string& edgesFile,
                     const Graph& graph);
```

---

## 五、权值扩展是怎么做的

要求是"权值可扩展 + 一层当前权值选择"，落成两层：

```text
上层（B/C/D）：只调 getCost()               ← 不关心用的是费用还是时间
        ▲
        │ 当前指标指针（activeMetric）
┌───────┴──────────────────────────────┐
│ Graph 内部：edgeTables[3 方式]        │
│   每个格子是 EdgeWeight               │
│   EdgeWeight::value[3 指标]           │
└──────────────────────────────────────┘
```

- 扩指标：在 `WeightMetric` 加一个枚举值、把 `METRIC_COUNT` 加一，矩阵自动多一列，`getCost` 自动可用。
- 扩方式：同理加 `TransportMode` 值 + `MODE_COUNT`。
- 切换：`graph.setActiveMetric(WeightMetric::TIME)`，之后 B 的 Dijkstra 求出来的就是"最省时间"而不是"最省钱"。

**为什么矩阵里一格存三个数而不是开九张矩阵**：一格一个结构体，城市间关系的三种指标天然在一起，扩容和拷贝只有一份代码，也不会出现"某张矩阵忘了填 INF"。

---

## 六、数据文件格式

`data/cities.txt`：每行一个城市名，`#` 开头为注释，UTF-8 无 BOM（带 BOM 也会被自动剥掉）。

`data/edges.txt`：每行 `起点 终点 方式 权值` 或 `起点 终点 方式 权值类型 权值`。

```text
北京 天津 ROAD 120          # 四字段 = 费用
北京 上海 RAILWAY TIME 95   # 五字段 = 指定指标
```

约束与校验（每条都返回**行号 + 中文原因**）：

| 检查 | 失败行为 |
|---|---|
| 文件打不开 | `ok=false`，`errorLine=0`，提示路径 |
| 城市名为空/包含空白/重复 | 报城市文件行号 |
| 城市文件里一个城市都没有 | 报错 |
| 边字段既不是 4 也不是 5 | 报边文件行号 |
| 城市名未在 cities.txt 中定义 | 报行号 + 城市名 |
| 方式不是 ROAD/RAILWAY/AIR | 报行号 |
| 权值不是 0..INF-1 的整数 | 报行号 |
| 同一 (起点,终点,方式,指标) 重复定义 | 报行号 |

当前数据：**22 个城市、60 条有向公路边**。其中「哈尔滨」故意不连任何边，用于验证不可达分支；「北京—天津」等是双向成对写入的有向边。

---

## 七、自测结果

编译（g++ 15.2，`-Wall -Wextra -pedantic`，零警告）：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iexperiment3 -o build/selftest.exe \
    experiment3/city_hash_table.cpp experiment3/graph.cpp experiment3/file_io.cpp \
    experiment3/dijkstra.cpp experiment3/path.cpp experiment3/tests/data_layer_self_test.cpp
./build/selftest.exe
```

结果：`checks=1119 failures=0`，**全部通过**。覆盖：

| 分类 | 内容 |
|---|---|
| 哈希表 | 2500 个中文城市名插入/查找、扩容后仍全部命中、重名拒绝、删除 |
| 图 | 容量 2→64 自动扩容后边权保留、三方式三指标独立、缺边返回 INF、非法参数拒绝 |
| 文件 | 正常加载 22 城、缺城市/重复边/负费用/未知方式/字段数错/BOM/文件不存在，全部精确报行号 |
| 落盘 | `saveGraphToFile` 后重新加载，城市数与边权一致 |
| 城市列表 | 容量不足、`nullptr`、容量 0 的边界 |
| 联调 | 调 B 的 `shortestPath`：北京→广州可达且路线非空、哈尔滨→北京不可达、起点=终点费用 0 |

---

## 八、遗留与待办

| 项 | 状态 |
|---|---|
| 分工文档里 `file_io` 归 D 的那一行 | **已同步修改**：`experiment3-division-plan.md` 中 file_io 与数据文件改归成员 A，成员 D 只保留 `main.cpp` |
| 铁路/航空数据 | 结构已就绪，等全组决定是否补数据（补数据即可，不动代码） |
| 主程序 `main.cpp` | D 负责，调用顺序见分工文档 |
| 自测程序是否入库 | 可保留作为验收证据；若团队不希望提交测试代码，删 `experiment3/tests/` 即可 |

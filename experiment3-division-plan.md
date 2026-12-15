# 实验三《城市间交通规划与导航》四人代码模块分工策划案

> 成员 A、B、C、D 可替换为实际姓名。

## 一、项目目标

使用 C/C++ 完成“最省钱与最省时间出行方案自动生成系统”，实现以下功能：

- 使用有向带权图表示城市交通网络，城市为节点，路线为边，费用和时间为两套权值。
- 支持公路、铁路、航空三种交通方式，同一城市对之间可存在多种路线。
- 自行实现改进的 Dijkstra 算法，允许不同交通方式混合换乘，根据当前权值求出最低总费用或最短总时间。
- 支持至少 20 个城市、50 条有向路线。
- 提供命令行交互，输入起点和终点后，输出最低费用或最短时间、完整路线及每段采用的交通方式。
- 按实验指导书要求自行实现核心数据结构与算法，包括路径逆转所需的栈。

## 二、代码模块划分

按照“每人负责独立代码文件，通过固定接口协作”的方式分工，避免多人同时修改同一模块。

```text
experiment3/
├── types.h                         # 公共类型，全员确认，成员A维护
├── graph.h / graph.cpp             # 成员A：图与城市信息
├── file_io.h / file_io.cpp         # 成员A：数据文件读取
├── dijkstra.h / dijkstra.cpp / shortest_path.cpp # 成员B：最短路径算法与结果封装
├── path.h / path.cpp               # 成员C：路径逆转与结果输出
├── main.cpp                        # 成员D：交互与程序流程
└── data/cities.txt、data/edges.txt # 成员A：城市及路线数据
```

## 三、四人代码分工

### 成员 A：数据层模块（图存储、文件读取与数据）

**负责文件：** `types.h`、`graph.h/.cpp`、`file_io.h/.cpp`、`data/cities.txt`、`data/edges.txt`

**需要实现：**

- `TransportMode` 枚举、`WeightMetric` 枚举（费用/时间两套权值）与 `PreInfo` 前驱结构体。
- `Graph` 类：三个邻接矩阵（公路/铁路/航空），每格保存两套权值（费用、时间），无路填 `INF`。
- 当前权值选择：`setActiveMetric` / `getActiveWeight`，供上层切换“最省钱”或“最省时间”。
- 城市编号是主键，城市名允许重复；按名字查编号可能得到多个结果。
- 边遍历接口：`getEdgeCount` / `getEdgeList`，供最小生成树、统计导出使用。
- 数据文件读取：城市文件与路线文件，出错时打印行号和原因；路线按城市编号引用端点，重复路线、未知方式、未知权值类型、字段数错误、编号越界均会被拒绝。
- 数据文件：22 个城市、118 条有向边（公路 60、铁路 38、航空 20），每条边都有费用和时间。

**对外接口（已实现）：**

```cpp
struct GraphEdge {
    int from;
    int to;
    TransportMode mode;
    int cost;
    int time;
};

class Graph {
public:
    Graph(int capacity);
    int addCity(const std::string& cityName);
    bool addRoute(int from, int to, TransportMode mode, int cost);
    bool addRouteWithMetric(int from, int to, TransportMode mode, WeightMetric metric, int value);

    int findCity(const std::string& cityName) const;
    int findCities(const std::string& cityName, int* ids, int capacity) const;
    int getCityCount() const;
    bool isValidCity(int cityId) const;
    std::string getCityName(int cityId) const;

    int getCost(int from, int to, TransportMode mode) const;
    int getWeight(int from, int to, TransportMode mode, WeightMetric metric) const;
    int getActiveWeight(int from, int to, TransportMode mode) const;
    void setActiveMetric(WeightMetric metric);
    WeightMetric getActiveMetric() const;

    int getEdgeCount() const;
    int getEdgeList(GraphEdge* edges, int capacity) const;
};

Graph* loadGraph(const std::string& citiesFile, const std::string& edgesFile);
```

**数据文件格式：**

| 文件 | 每行格式 |
|---|---|
| `data/cities.txt` | 一个城市名，`#` 开头为注释，空行忽略；**城市编号 = 有效行的顺序（从 0 开始）**，城市名允许重复 |
| `data/edges.txt` | `起点编号 终点编号 方式 费用`（4 字段，费用）；或 `起点编号 终点编号 方式 TIME 分钟`（5 字段，时间）；方式取 `ROAD` / `RAILWAY` / `AIR` |

有向边，反向需单独写一行。`getCost` 始终返回费用；路径规划和路线文本使用 `getActiveWeight`，按时间规划前调用 `setActiveMetric(WeightMetric::TIME)`。

按名字查编号：`findCity` 返回编号最小的匹配（重名时只给一个）；需要全部同名城市用 `findCities(name, ids, capacity)`，返回写入个数（受 `capacity` 限制）。系统内部（算法、路线文本、前端传参）一律用编号，不依赖名字唯一。

**模块边界：**只负责图数据的存储、查询与文件读取，不实现 Dijkstra 算法，不做界面。

### 成员 B：最短路径算法模块

**负责文件：** `dijkstra.h`、`dijkstra.cpp`、`shortest_path.cpp`

**需要实现：**

- 自行编写 Dijkstra 算法，并维护距离数组、访问标记数组和前驱数组。
- 每次松弛城市 `u` 到城市 `v` 时，通过 `getActiveWeight` 分别读取三种交通方式的当前权值，选择可行且权值最小的方式。
- 根据图的当前权值类型计算最低费用或最短时间，调用方通过 `setActiveMetric` 切换。
- 在前驱数组中同时记录前驱城市和交通方式。
- 处理起点等于终点、终点不可达等情况。
- `dijkstra.cpp` 只实现核心算法，`shortest_path.cpp` 负责校验参数、调用路径还原并封装查询结果。

**对外接口：**

```cpp
bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int modeMask,
    int& minWeight,
    PreInfo preInfo[]
);
```

返回 `true` 表示可达，`minWeight` 保存当前权值类型下的最小总值，`preInfo` 交给成员 C 还原路线。为兼容现有调用，`ShortestPathResult.totalCost` 在费用模式下保存总费用，在时间模式下保存总分钟数。

**模块边界：**不负责文件读取和路径逆转，不直接打印路线。

### 成员 C：路径处理与输出模块

**负责文件：** `path.h`、`path.cpp`

**需要实现：**

- 自行实现链式栈或顺序栈，不直接使用现成栈替代核心实现。
- 从终点开始读取 `preInfo`，将路径节点依次入栈。
- 通过出栈得到从起点到终点的正向路线。
- 保存每一段路线使用的交通方式。
- 根据图模块查询各路段的当前权值，格式化输出完整方案；费用模式使用“元”，时间模式使用“分钟”。

**建议对外接口：**

```cpp
bool buildPath(
    const Graph& graph,
    int start,
    int end,
    const PreInfo preInfo[],
    Path& path
);

void printPath(
    const Graph& graph,
    const Path& path,
    int totalCost
);
```

**输出格式：**

```text
A市 --公路（50元）--> C市 --航空（80元）--> B市
最低总费用：130元

A市 --铁路（45分钟）--> C市 --航空（60分钟）--> B市
最低总时间：105分钟
```

**模块边界：**只处理算法已经生成的前驱信息，不修改 Dijkstra 算法。

### 成员 D：主程序模块

**负责文件：** `main.cpp`

**需要实现：**

- 在 `main.cpp` 中实现命令行交互，串联所有模块。
- 调用成员 A 的 `loadGraph` 加载数据，返回空指针时打印失败信息并退出。
- 调用成员 A 的 `findCity` 把用户输入的城市名转成编号，`getCityName` 反向显示。
- 调用成员 B、C 的算法与输出接口，打印完整方案。
- 按需扩充 `data/edges.txt` 中的路线数据（铁路、航空），并在报告中说明场景覆盖。

**主程序调用顺序：**

```text
loadGraph（成员A）
  → 输入起点和终点
  → findCity（成员A）转换编号
  → shortestPath / dijkstra（成员B）
  → buildRouteText（成员C）
  → 输出结果
  → delete graph（成员A 的对象由 D 释放）
```

**模块边界：**不重复实现图存储、文件解析、最短路径算法和栈。

## 四、模块依赖关系

```text
成员D：main 交互、串联流程
          ↓
成员A：文件读写 + Graph 图数据
          ↓
成员B：Dijkstra 计算 minWeight 和 preInfo
          ↓
成员C：栈逆转路径并输出结果
```

## 五、共同编码约定

- 所有成员共同使用 `types.h` 中的枚举和结构体，不各自重复定义。
- 无边路线统一用 `INF` 表示，费用和时间必须为非负数。
- 城市编号统一从 `0` 开始，非法编号统一返回 `-1`。
- `preInfo[v]` 表示“前往城市 `v` 的前驱城市及其到 `v` 的交通方式”。
- 每人只修改自己负责的文件；公共接口需要变更时，必须先由全组确认。
- 每位成员在合并代码前完成本模块自测，最终共同验证混合交通、直达、中转、不可达和非法输入等场景。

## 六、代码规范

### 1. 语言与文件组织

- 统一使用 C++11 或更高版本，全组保持编译器和编译参数一致。
- 源文件统一使用 UTF-8 编码，文件名采用小写字母和下划线，如 `file_io.cpp`。
- 每个模块由同名头文件和源文件组成；头文件只放类型、常量及函数声明，具体实现放在 `.cpp` 文件中。
- 头文件使用包含保护宏，防止重复包含；不在头文件中书写 `using namespace std;`。
- 标准库类型统一添加 `std::` 前缀，例如 `std::string`。

### 2. 命名规范

- 类、结构体和枚举类型使用大驼峰命名，如 `Graph`、`TransportMode`、`PreInfo`。
- 函数和普通变量使用小驼峰命名，如 `addRoute`、`findCity`、`minWeight`、`cityCount`。
- 常量、宏和枚举值使用全大写加下划线，如 `INF`、`ROAD`、`RAILWAY`、`AIR`。
- 名称应表达实际含义，除短循环中的 `i`、`j` 外，不使用 `a`、`b`、`temp` 等无意义名称。
- 同一概念保持同一叫法，不混用“顶点编号”“城市编号”等多个变量名称。

### 3. 排版规范

- 使用 4 个空格缩进，不使用 Tab。
- 全组统一大括号风格；即使 `if`、`for`、`while` 只有一条语句，也保留大括号。
- 每行只写一条语句，在二元运算符两侧保留空格。
- 指针和引用符号统一靠近类型，例如 `const Graph& graph`、`int* dist`。
- 不保留废弃代码和无关的调试输出。

### 4. 函数与接口规范

- 一个函数只承担一项明确职责，过长的算法逻辑应拆分为有意义的辅助函数。
- 只读对象使用常量引用传参，如 `const Graph& graph`，避免不必要的复制和修改。
- 公共接口应检查城市编号、费用、数组长度和文件打开状态，失败时返回明确状态或给出清晰提示。
- 不使用可被多个模块随意修改的全局变量；模块间仅通过已约定的函数接口传递数据。
- 修改公共函数的名称、参数或返回值前，必须同步修改头文件、调用位置和本文档。

### 5. 数据结构与内存规范

- 图、Dijkstra 算法和路径逆转栈按照实验要求自行实现，不直接使用现成容器或算法替代核心实现。
- 动态数组使用 `new[]` 申请时必须使用 `delete[]` 释放，禁止混用 `delete`。
- `Graph` 中动态申请的邻接矩阵由 `Graph` 统一释放；未实现深拷贝前，不得随意复制 `Graph` 对象。
- 访问数组前检查下标范围，指针使用前检查是否为空。
- 前驱数组初始化时统一设置 `preVex = -1`、`transportMode = TransportMode::NONE`。
- 计算 `dist[u] + weight` 前，先确认节点已可达且路线存在，避免对 `INF` 运算造成溢出。

### 6. 函数命名与代码可读性

- 代码中不写注释，包括行内注释、块注释和函数说明注释。
- 函数作用必须通过函数名准确表达，优先使用“动词＋宾语”，如 `addRoute`、`loadGraph`、`buildPath`、`printPath`。
- 避免使用 `func1`、`processData`、`handle` 等无法说明具体作用的函数名。
- 如果一个函数的名称无法准确概括其作用，应重新命名或拆分函数，而不是依靠注释解释。
- 通过有意义的变量名、明确的枚举值、短函数和清晰的控制结构表达代码逻辑。

### 7. 提交前检查

- 代码能够独立编译，无影响运行的警告和错误。
- 已完成本模块自测，不提交临时调试代码、编译产物或测试输出文件。
- 不修改其他成员负责的模块；确需修改时，先沟通并确认接口影响。
- 最终合并后统一检查代码格式，并使用完整数据验证最低费用、最短时间和具体路线及交通方式输出。

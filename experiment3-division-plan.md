# 实验三《城市间交通规划与导航》四人代码模块分工策划案

> 成员 A、B、C、D 可替换为实际姓名。

## 一、项目目标

使用 C/C++ 完成“最省钱出行方案自动生成系统”，实现以下功能：

- 使用有向带权图表示城市交通网络，城市为节点，路线为边，费用为权值。
- 支持公路、铁路、航空三种交通方式，同一城市对之间可存在多种路线。
- 自行实现改进的 Dijkstra 算法，允许不同交通方式混合换乘，求出最低总费用。
- 支持至少 20 个城市、50 条有向路线。
- 提供命令行交互，输入起点和终点后，输出最低费用、完整路线及每段采用的交通方式。
- 按实验指导书要求自行实现核心数据结构与算法，包括路径逆转所需的栈。

## 二、代码模块划分

按照“每人负责独立代码文件，通过固定接口协作”的方式分工，避免多人同时修改同一模块。

```text
experiment3/
├── types.h                   # 公共类型，全员确认，成员A维护
├── graph.h / graph.cpp       # 成员A：图与城市信息
├── dijkstra.h / dijkstra.cpp # 成员B：最短路径算法
├── path.h / path.cpp         # 成员C：路径逆转与结果输出
├── file_io.h / file_io.cpp   # 成员D：数据文件读取
├── main.cpp                  # 成员D：交互与程序流程
└── data/routes.txt           # 成员D：城市及路线数据
```

## 三、四人代码分工

### 成员 A：图存储模块

**负责文件：** `types.h`、`graph.h`、`graph.cpp`

**需要实现：**

- `TransportMode` 枚举：公路、铁路、航空、无路线。
- `PreInfo` 前驱结构体：前驱城市编号、前驱到当前城市的交通方式。
- `Graph` 类或结构体。
- 城市名称与城市编号之间的转换。
- 三个邻接矩阵，分别保存公路、铁路和航空费用。
- 添加城市、添加有向路线、查询路线费用等函数。

**建议对外接口：**

```cpp
int findCity(const string& name) const;
bool addCity(const string& name);
bool addRoute(int from, int to, TransportMode mode, int cost);
int getCost(int from, int to, TransportMode mode) const;
int getCityCount() const;
string getCityName(int id) const;
```

**模块边界：**只负责图数据的存储和查询，不实现 Dijkstra 算法。

### 成员 B：最短路径算法模块

**负责文件：** `dijkstra.h`、`dijkstra.cpp`

**需要实现：**

- 自行编写 Dijkstra 算法。
- 定义并维护距离数组、访问标记数组和前驱数组。
- 每次松弛城市 `u` 到城市 `v` 时，分别读取三种交通方式的费用，选择可行且费用最小的方式。
- 在前驱数组中同时记录前驱城市和交通方式。
- 处理起点等于终点、终点不可达等情况。

**建议对外接口：**

```cpp
bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int& minCost,
    PreInfo preInfo[]
);
```

返回 `true` 表示可达，`minCost` 保存最低费用，`preInfo` 交给成员 C 还原路线。

**模块边界：**不负责文件读取、路径逆转和屏幕输出。

### 成员 C：路径处理与输出模块

**负责文件：** `path.h`、`path.cpp`

**需要实现：**

- 自行实现链式栈或顺序栈，不直接使用现成栈替代核心实现。
- 从终点开始读取 `preInfo`，将路径节点依次入栈。
- 通过出栈得到从起点到终点的正向路线。
- 保存每一段路线使用的交通方式。
- 根据图模块查询各路段费用，格式化输出完整方案。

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
```

**模块边界：**只处理算法已经生成的前驱信息，不修改 Dijkstra 算法。

### 成员 D：文件读取与主程序模块

**负责文件：** `file_io.h`、`file_io.cpp`、`main.cpp`、`data/routes.txt`

**需要实现：**

- 编写路线数据文件的读取和解析函数。
- 调用成员 A 的接口，将城市和路线写入图。
- 检查费用是否合法、城市编号是否有效、路线字段是否完整。
- 准备不少于 20 个城市、50 条有向路线的数据，包含三种交通方式及混合换乘场景。
- 在 `main.cpp` 中实现命令行交互，串联所有模块。

**建议对外接口：**

```cpp
bool loadGraph(const string& filename, Graph& graph);
```

**主程序调用顺序：**

```text
读取文件
  → 构建 Graph
  → 输入起点和终点
  → 查找城市编号
  → 调用 dijkstra
  → 调用 buildPath
  → 调用 printPath
```

**模块边界：**不重复实现图存储、最短路径算法和栈。

## 四、模块依赖关系

```text
成员D：文件读取、main 交互
          ↓
成员A：Graph 图数据
          ↓
成员B：Dijkstra 计算 minCost 和 preInfo
          ↓
成员C：栈逆转路径并输出结果
```

## 五、共同编码约定

- 所有成员共同使用 `types.h` 中的枚举和结构体，不各自重复定义。
- 无边路线统一用 `INF` 表示，费用必须为非负数。
- 城市编号统一从 `0` 开始，非法编号统一返回 `-1`。
- `preInfo[v]` 表示“前往城市 `v` 的前驱城市及其到 `v` 的交通方式”。
- 每人只修改自己负责的文件；公共接口需要变更时，必须先由全组确认。
- 每位成员在合并代码前完成本模块自测，最终共同验证混合交通、直达、中转、不可达和非法输入等场景。

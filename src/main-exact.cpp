#include <bits/stdc++.h>
using namespace std;

pair<vector<int>, int> zykov(const vector<vector<int>> &graph) {
    int n = static_cast<int>(graph.size());
    if (n == 0)
        return {{}, 0};

    vector<vector<bool>> adj(n, vector<bool>(n, false));
    for (int u = 0; u < n; ++u) {
        for (int v : graph[u]) {
            if (u != v && v >= 0 && v < n) {
                adj[u][v] = true;
                adj[v][u] = true;
            }
        }
    }

    int bestCount = n + 1;
    vector<int> bestColors(n, 0);

    function<void(const vector<vector<int>> &, const vector<vector<bool>> &)> solve = [&](const vector<vector<int>> &comp, const vector<vector<bool>> &mat) {
        int m = static_cast<int>(comp.size());
        if (m == 0)
            return;

        int u = -1, v = -1;
        for (int i = 0; i < m && u == -1; ++i) {
            for (int j = i + 1; j < m; ++j) {
                if (!mat[i][j]) {
                    u = i;
                    v = j;
                    break;
                }
            }
        }

        if (u == -1) {
            if (m < bestCount) {
                bestCount = m;
                vector<int> candidate(n, 0);
                for (int c = 0; c < m; ++c) {
                    for (int orig : comp[c]) {
                        candidate[orig] = c;
                    }
                }
                bestColors = candidate;
            }
            return;
        }

        if (m >= bestCount)
            return;

        {
            vector<vector<int>> nextComp;
            nextComp.reserve(m);
            for (int i = 0; i < m; ++i) {
                if (i != u && i != v)
                    nextComp.push_back(comp[i]);
            }
            vector<int> merged = comp[u];
            merged.insert(merged.end(), comp[v].begin(), comp[v].end());
            nextComp.push_back(std::move(merged));

            int nm = static_cast<int>(nextComp.size());
            int mergedIdx = nm - 1;
            vector<vector<bool>> nextMat(nm, vector<bool>(nm, false));

            auto mapIdx = [&](int idx) -> int {
                if (idx == u || idx == v)
                    return mergedIdx;
                int shift = (idx > u ? 1 : 0) + (idx > v ? 1 : 0);
                return idx - shift;
            };

            for (int i = 0; i < m; ++i) {
                for (int j = i + 1; j < m; ++j) {
                    if (mat[i][j]) {
                        int ni = mapIdx(i);
                        int nj = mapIdx(j);
                        if (ni != nj) {
                            nextMat[ni][nj] = true;
                            nextMat[nj][ni] = true;
                        }
                    }
                }
            }

            solve(nextComp, nextMat);
        }

        {
            vector<vector<bool>> nextMat = mat;
            nextMat[u][v] = true;
            nextMat[v][u] = true;
            solve(comp, nextMat);
        }
    };

    vector<vector<int>> initialComp(n);
    for (int i = 0; i < n; ++i)
        initialComp[i] = {i};

    solve(initialComp, adj);

    return {bestColors, bestCount};
}

vector<vector<int>> buildSelectedGraph(const vector<int> &selection, const vector<set<int>> &fullGraph) {

    int groupCount = selection.size();

    vector<int> selectedId(fullGraph.size(), -1);
    for (int i = 0; i < groupCount; ++i)
        selectedId[selection[i]] = i;

    vector<vector<int>> selectedGraph(groupCount);

    for (int i = 0; i < groupCount; ++i) {
        int originalTask = selection[i];

        for (int neighbor : fullGraph[originalTask]) {
            if (selectedId[neighbor] != -1)
                selectedGraph[i].push_back(selectedId[neighbor]);
        }
    }

    return selectedGraph;
}

int evaluate(const vector<int> &selection, const vector<set<int>> &fullGraph) {

    vector<vector<int>> selectedGraph =
        buildSelectedGraph(selection, fullGraph);

    auto [colors, colorCount] = zykov(selectedGraph);
    return colorCount;
}

void searchSelections(
    int group,
    int groupCount,
    int tasksPerGroup,
    vector<int> &currentSelection,
    vector<int> &bestSelection,
    int &bestWorkerCount,
    const vector<set<int>> &graph) {
    if (group == groupCount) {
        int workers = evaluate(currentSelection, graph);

        if (workers < bestWorkerCount) {
            bestWorkerCount = workers;
            bestSelection = currentSelection;
        }
        return;
    }

    for (int j{0}; j < tasksPerGroup; ++j) {
        int task = group * tasksPerGroup + j;
        currentSelection.push_back(task);

        searchSelections(
            group + 1, groupCount, tasksPerGroup,
            currentSelection, bestSelection, bestWorkerCount, graph);

        currentSelection.pop_back();
    }
}

int main() {
    int groupCount, tasksPerGroup;

    cout << "Number of groups: ";
    cin >> groupCount;

    cout << "Tasks per group: ";
    cin >> tasksPerGroup;

    if (groupCount <= 0 || tasksPerGroup <= 0) {
        cerr << "Both numbers must be greater than zero.\n";
        return 1;
    }

    int taskCount = groupCount * tasksPerGroup;

    vector<string> taskName(taskCount);
    unordered_map<string, int> idOf;

    for (int task = 0; task < taskCount; ++task) {
        cout << "Name of task " << task << ": ";
        cin >> taskName[task];

        if (idOf.count(taskName[task])) {
            cerr << "Task names must be unique.\n";
            return 1;
        }

        idOf[taskName[task]] = task;
    }

    vector<set<int>> graph(taskCount);

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    for (int task = 0; task < taskCount; ++task) {
        cout << "Tasks conflicting with " << taskName[task]
             << " (space-separated): ";

        string line;
        getline(cin, line);
        istringstream input(line);

        string conflictName;
        while (input >> conflictName) {
            if (!idOf.count(conflictName)) {
                cerr << "Unknown task: " << conflictName << '\n';
                return 1;
            }

            int neighbor = idOf[conflictName];

            if (neighbor == task) {
                cerr << "A task cannot conflict with itself.\n";
                return 1;
            }

            graph[task].insert(neighbor);
            graph[neighbor].insert(task);
        }
    }

    vector<int> bestSelection;
    int bestWorkerCount = INT_MAX;

    vector<int> currentSelection;

    searchSelections(
            0, groupCount, tasksPerGroup,
            currentSelection, bestSelection, bestWorkerCount, graph
            );

    vector<vector<int>> bestGraph = buildSelectedGraph(bestSelection, graph);

    cout << "\nBest selection found:\n";

    cout << "Workers needed: " << bestWorkerCount << '\n';

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

// The return is {color assigned to each vertex, number of colors used}
pair<vector<int>, int> dsatur(const vector<vector<int>> &graph) {
    int n = graph.size();
    vector<int> color(n, -1); // -1 indicates not colored yet

    for (int step = 0; step < n; ++step) {
        int best = -1;
        int bestSaturation = -1;
        int bestDegree = -1;

        // Pick uncolored vertex with the highest saturation
        // If tied, pick the one with the most neighbors
        for (int v = 0; v < n; ++v) {
            if (color[v] != -1)
                continue;

            set<int> neighborColors;
            for (int neighbor : graph[v]) {
                if (color[neighbor] != -1)
                    neighborColors.insert(color[neighbor]);
            }

            int saturation = neighborColors.size();
            int degree = graph[v].size();

            if (saturation > bestSaturation ||
                (saturation == bestSaturation && degree > bestDegree)) {
                best = v;
                bestSaturation = saturation;
                bestDegree = degree;
            }
        }

        // Find the smallest color not used by a neighbor
        set<int> unavailableColors;
        for (int neighbor : graph[best]) {
            if (color[neighbor] != -1)
                unavailableColors.insert(color[neighbor]);
        }

        int chosenColor = 0;
        while (unavailableColors.count(chosenColor))
            ++chosenColor;

        color[best] = chosenColor;
    }

    // Colors start at 0, so the number of colors is largest color + 1
    int colorCount = 0;
    for (int c : color)
        colorCount = max(colorCount, c + 1);

    return {color, colorCount};
}

// Build graph with only select tasks
vector<vector<int>> buildSelectedGraph(const vector<int> &selection, const vector<set<int>> &fullGraph) {

    int groupCount = selection.size();

    // Map original task IDs to IDs in the smaller selected graph
    vector<int> selectedId(fullGraph.size(), -1);
    for (int i = 0; i < groupCount; ++i)
        selectedId[selection[i]] = i;

    vector<vector<int>> selectedGraph(groupCount);

    // Keep edge only when both tasks at its ends were selected
    for (int i = 0; i < groupCount; ++i) {
        int originalTask = selection[i];

        for (int neighbor : fullGraph[originalTask]) {
            if (selectedId[neighbor] != -1)
                selectedGraph[i].push_back(selectedId[neighbor]);
        }
    }

    return selectedGraph;
}

// Build a selected graph, color it, and return the number of colors
int evaluate(const vector<int> &selection, const vector<set<int>> &fullGraph) {

    vector<vector<int>> selectedGraph =
        buildSelectedGraph(selection, fullGraph);

    auto [colors, colorCount] = dsatur(selectedGraph);
    return colorCount;
}

// GRASP: choose one task from each group.
// Candidate score is the DSATUR color count for the partial selection.
vector<int> constructSolution(int groupCount, int tasksPerGroup, const vector<set<int>> &graph, double alpha, mt19937 &rng) {
    vector<int> selection;

    for (int group = 0; group < groupCount; ++group) {
        // Each candidate has a task ID and its score
        vector<pair<int, int>> candidates;

        // Try each task in the group as the next choice
        for (int j = 0; j < tasksPerGroup; ++j) {
            int task = group * tasksPerGroup + j;

            vector<int> trial = selection;
            trial.push_back(task);

            int score = evaluate(trial, graph);
            candidates.push_back({task, score});
        }

        // Find the best and worst scores in this group
        int bestScore = INT_MAX;
        int worstScore = INT_MIN;

        for (auto [task, score] : candidates) {
            bestScore = min(bestScore, score);
            worstScore = max(worstScore, score);
        }

        // The RCL (restricted candidates list) contains candidates whose score is close to the best
        double threshold =
            bestScore + alpha * (worstScore - bestScore);

        vector<int> rcl;
        for (auto [task, score] : candidates) {
            if (score <= threshold)
                rcl.push_back(task);
        }

        // Pick randomly from the RCL
        uniform_int_distribution<int> pick(0, rcl.size() - 1);
        selection.push_back(rcl[pick(rng)]);
    }

    return selection;
}

// Try replacing one selected task with another task from the same group
// Keep improving changes until no single replacement helps
void improveSolution(vector<int> &selection, int tasksPerGroup, const vector<set<int>> &graph) {
    bool improved = true;

    while (improved) {
        improved = false;

        int currentBestScore = evaluate(selection, graph);
        vector<int> bestSelection = selection;

        for (int group = 0; group < static_cast<int>(selection.size()); ++group) {
            int firstTaskInGroup = group * tasksPerGroup;

            for (int j = 0; j < tasksPerGroup; ++j) {
                int replacement = firstTaskInGroup + j;

                if (replacement == selection[group])
                    continue;

                vector<int> trial = selection;
                trial[group] = replacement;

                int trialScore = evaluate(trial, graph);

                if (trialScore < currentBestScore) {
                    currentBestScore = trialScore;
                    bestSelection = trial;
                    improved = true;
                }
            }
        }

        if (improved)
            selection = bestSelection;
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

    // taskName[id] stores the task's name
    // idOf[name] gives the task's ID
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

    // Read conflicts and build an undirected graph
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

            // Store both directions
            graph[task].insert(neighbor);
            graph[neighbor].insert(task);
        }
    }

    // GRASP settings
    const int iterations = 500;
    const double alpha = 0.25;
    mt19937 rng(random_device{}());

    vector<int> bestSelection;
    int bestWorkerCount = INT_MAX;

    // Build and improve many candidate selections
    for (int iteration = 0; iteration < iterations; ++iteration) {
        vector<int> selection = constructSolution(groupCount, tasksPerGroup, graph, alpha, rng);

        improveSolution(selection, tasksPerGroup, graph);

        int workers = evaluate(selection, graph);

        if (workers < bestWorkerCount) {
            bestWorkerCount = workers;
            bestSelection = selection;
        }
    }

    // Build the best selection's graph and color it once more
    vector<vector<int>> bestGraph = buildSelectedGraph(bestSelection, graph);

    auto [bestColors, workerCount] = dsatur(bestGraph);

    cout << "\nBest selection found:\n";
    for (int group = 0; group < groupCount; ++group) {
        cout << taskName[bestSelection[group]]
             << ": color " << bestColors[group] << '\n';
    }

    cout << "Workers needed: " << workerCount << '\n';
    cout << "GRASP iterations: " << iterations << '\n';

    return 0;
}

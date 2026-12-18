/* Only this translation unit depends on Boost or C++. */
extern "C"
{
#include <cat89/graph_boost.h>
}

#include <algorithm>
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/astar_search.hpp>
#include <boost/graph/breadth_first_search.hpp>
#include <boost/graph/connected_components.hpp>
#include <boost/graph/depth_first_search.hpp>
#include <boost/graph/strong_components.hpp>
#include <boost/graph/topological_sort.hpp>
#include <boost/pending/queue.hpp>
#include <boost/property_map/property_map.hpp>
#include <cmath>
#include <exception>
#include <functional>
#include <limits>
#include <map>
#include <new>
#include <set>
#include <vector>

namespace cat89_graph_detail
{

using Vertex = std::size_t;
const double infinity = std::numeric_limits<double>::infinity();

struct Failure
{
    cat89_status status;
};

struct Stop
{
    cat89_graph_outcome outcome;
};

struct Goal
{
    Vertex vertex;
};

void require(cat89_status status)
{
    if (status != CAT89_OK)
        throw Failure{status};
}

struct Edge
{
    Vertex from = 0;
    Vertex to = 0;
    std::size_t id = 0;
    double cost = 0;
    bool artificial = false;
};

bool operator==(const Edge &a, const Edge &b)
{
    return a.from == b.from && a.to == b.to && a.id == b.id &&
           a.artificial == b.artificial;
}

bool operator!=(const Edge &a, const Edge &b)
{
    return !(a == b);
}

/* C callbacks never see an escaping C++ exception. A failure during
 * enumeration is stored and rethrown only after the C callback returns. */
class LazyGraph
{
  public:
    using vertex_descriptor = Vertex;
    using edge_descriptor = Edge;
    using directed_category = boost::directed_tag;
    using edge_parallel_category = boost::allow_parallel_edge_tag;
    using traversal_category = boost::incidence_graph_tag;
    using out_edge_iterator = std::vector<Edge>::const_iterator;
    using degree_size_type = std::size_t;
    using vertices_size_type = std::size_t;
    using edges_size_type = std::size_t;

    static Vertex null_vertex()
    {
        return std::numeric_limits<Vertex>::max();
    }

    const cat89_graph_view *view = nullptr;
    const cat89_graph_options *options = nullptr;
    bool weighted = false;
    mutable std::vector<Vertex> ids;
    mutable std::map<Vertex, Vertex> index;
    mutable std::map<Vertex, std::vector<Edge>> adjacency;
    std::vector<Vertex> roots;
    mutable std::size_t expanded = 0;
    mutable std::size_t generated = 0;
    mutable std::size_t examined = 0;

    LazyGraph() = default;
    LazyGraph(const cat89_graph_view *v, const cat89_graph_options *o, bool w)
        : view(v), options(o), weighted(w)
    {
    }

    void poll() const
    {
        if (options->cancelled && options->cancelled(options->cancel_ctx))
            throw Stop{CAT89_GRAPH_CANCELLED};
    }

    static void take(std::size_t &count, std::size_t limit)
    {
        if ((limit && count >= limit) ||
            count == std::numeric_limits<std::size_t>::max())
            throw Stop{CAT89_GRAPH_LIMIT};
        ++count;
    }

    Vertex intern(Vertex id) const
    {
        if (view->finite && id >= view->vertices)
            throw Failure{CAT89_DOMAIN};
        auto it = index.find(id);
        if (it != index.end())
            return it->second;
        poll();
        if ((options->max_discovered &&
             ids.size() >= options->max_discovered) ||
            ids.size() >= null_vertex() - 1)
            throw Stop{CAT89_GRAPH_LIMIT};
        const Vertex v = ids.size() + 1; // 0 is virtual multi-source root
        ids.push_back(id);
        index.emplace(id, v);
        return v;
    }

    Vertex external(Vertex v) const
    {
        return ids.at(v - 1);
    }

    void expand(Vertex v) const
    {
        poll();
        if (v != 0)
            take(expanded, options->max_expanded);
    }

    void examine(const Edge &e) const
    {
        poll();
        if (!e.artificial)
            take(examined, options->max_examined_edges);
    }

    struct Emit
    {
        const LazyGraph *g;
        Vertex from;
        std::vector<Edge> *edges;
        std::set<std::size_t> seen;
        std::exception_ptr failure;
    };

    static cat89_status emit(void *ctx, const cat89_graph_arc *arc) noexcept
    {
        auto &e = *static_cast<Emit *>(ctx);
        if (e.failure)
            return CAT89_CALLBACK;
        try
        {
            e.g->poll();
            if (!arc || !std::isfinite(arc->cost) ||
                (e.g->weighted && arc->cost < 0))
                throw Failure{CAT89_DOMAIN};
            take(e.g->generated, e.g->options->max_examined_edges);
            if (!e.seen.insert(arc->edge).second)
                throw Failure{CAT89_DOMAIN};
            const Vertex to = e.g->intern(arc->target);
            e.edges->push_back(Edge{e.from, to, arc->edge, arc->cost, false});
            return CAT89_OK;
        }
        catch (...)
        {
            e.failure = std::current_exception();
            return CAT89_CALLBACK;
        }
    }

    const std::vector<Edge> &load(Vertex v) const
    {
        const auto old = adjacency.find(v);
        if (old != adjacency.end())
            return old->second;
        poll();
        auto &edges = adjacency[v];
        if (v == 0)
        {
            for (Vertex root : roots)
                edges.push_back(Edge{0, root, 0, 0, true});
        }
        else
        {
            Emit state{this, v, &edges, {}, {}};
            const cat89_status status =
                view->successors(view->ctx, external(v), emit, &state);
            if (state.failure)
                std::rethrow_exception(state.failure);
            require(status);
        }
        return edges;
    }
};

Vertex source(const Edge &e, const LazyGraph &)
{
    return e.from;
}
Vertex target(const Edge &e, const LazyGraph &)
{
    return e.to;
}

std::pair<LazyGraph::out_edge_iterator, LazyGraph::out_edge_iterator>
out_edges(Vertex v, const LazyGraph &g)
{
    const auto &edges = g.load(v);
    return {edges.begin(), edges.end()};
}

std::size_t out_degree(Vertex v, const LazyGraph &g)
{
    return g.load(v).size();
}

/* Default-initialized maps are essential for implicit graphs. BGL must
 * never read a newly interned vertex as distance zero. Copies of these
 * lightweight property maps refer to the same storage. */
template <class T> struct Map
{
    using key_type = Vertex;
    using value_type = T;
    using reference = T;
    using category = boost::read_write_property_map_tag;
    std::map<Vertex, T> *data = nullptr;
    T initial{};
};

template <class T> T get(const Map<T> &m, Vertex v)
{
    auto it = m.data->find(v);
    return it == m.data->end() ? m.initial : it->second;
}

template <class T> void put(const Map<T> &m, Vertex v, T value)
{
    (*m.data)[v] = value;
}

struct Weight
{
    using key_type = Edge;
    using value_type = double;
    using reference = double;
    using category = boost::readable_property_map_tag;
};

double get(Weight, const Edge &e)
{
    return e.cost;
}

struct Add
{
    double operator()(double a, double b) const
    {
        if (a == infinity)
            return a;
        const double result = a + b;
        if (!std::isfinite(result))
            throw Failure{CAT89_DOMAIN};
        return result;
    }
};

struct Search
{
    LazyGraph &g;
    const cat89_graph_query &query;
    std::map<Vertex, double> distances;
    std::map<Vertex, double> ranks;
    std::map<Vertex, Vertex> predecessors;
    std::map<Vertex, boost::default_color_type> colors;
    std::map<Vertex, Edge> pred_edge;
    std::set<Vertex> seen;
    std::vector<Vertex> order;

    Search(LazyGraph &graph, const cat89_graph_query &q) : g(graph), query(q)
    {
    }

    double h(Vertex v) const
    {
        double value = 0;
        if (v != 0 && query.heuristic)
            require(query.heuristic(query.ctx, g.external(v), &value));
        if (!std::isfinite(value) || value < 0)
            throw Failure{CAT89_DOMAIN};
        return value;
    }

    void discover(Vertex v)
    {
        if (v != 0 && seen.insert(v).second)
            order.push_back(v);
    }

    void expand(Vertex v)
    {
        g.expand(v);
        if (v != 0 && query.goal)
        {
            int yes = 0;
            require(query.goal(query.ctx, g.external(v), &yes));
            if (yes)
            {
                if (query.algorithm == CAT89_GRAPH_ASTAR &&
                    query.heuristic_admissible && h(v) != 0)
                    throw Failure{CAT89_DOMAIN};
                throw Goal{v};
            }
        }
    }

    void tree(const Edge &e)
    {
        pred_edge[e.to] = e;
        distances[e.to] = Add{}(distances.at(e.from), e.artificial ? 0.0 : 1.0);
    }

    cat89_graph_step step(const Edge &e) const
    {
        return {g.external(e.from), {e.id, g.external(e.to), e.cost}};
    }

    void run()
    {
        for (std::size_t i = 0; i < query.source_count; ++i)
        {
            const Vertex v = g.intern(query.sources[i]);
            if (std::find(g.roots.begin(), g.roots.end(), v) == g.roots.end())
                g.roots.push_back(v);
        }
        const Vertex root = g.roots.size() == 1 ? g.roots.front() : 0;
        distances[root] = 0;
        Map<boost::default_color_type> color{&colors, boost::white_color};
        if (query.algorithm == CAT89_GRAPH_BFS)
        {
            boost::queue<Vertex> queue;
            boost::breadth_first_visit(g, root, queue, BFS(this), color);
        }
        else if (query.algorithm == CAT89_GRAPH_DFS)
        {
            boost::depth_first_visit(g, root, DFS(this), color);
        }
        else
        {
            ranks[root] = h(root);
            predecessors[root] = root;
            Map<Vertex> pred{&predecessors, LazyGraph::null_vertex()};
            Map<double> rank{&ranks, infinity}, dist{&distances, infinity};
            boost::astar_search_no_init(
                g, root, Heuristic{this}, AStar(this), pred, rank, dist,
                Weight{}, color, boost::typed_identity_property_map<Vertex>{},
                std::less<double>{}, Add{}, infinity, 0.0);
        }
    }

    struct BFS : boost::default_bfs_visitor
    {
        Search *s;
        explicit BFS(Search *p) : s(p)
        {
        }
        void discover_vertex(Vertex v, const LazyGraph &) const
        {
            s->discover(v);
        }
        void examine_vertex(Vertex v, const LazyGraph &) const
        {
            s->expand(v);
        }
        void examine_edge(const Edge &e, const LazyGraph &) const
        {
            s->g.examine(e);
        }
        void tree_edge(const Edge &e, const LazyGraph &) const
        {
            s->tree(e);
        }
    };

    struct DFS : boost::default_dfs_visitor
    {
        Search *s;
        explicit DFS(Search *p) : s(p)
        {
        }
        void discover_vertex(Vertex v, const LazyGraph &) const
        {
            s->discover(v);
            s->expand(v);
        }
        void examine_edge(const Edge &e, const LazyGraph &) const
        {
            s->g.examine(e);
        }
        void tree_edge(const Edge &e, const LazyGraph &) const
        {
            s->tree(e);
        }
    };

    struct AStar : boost::default_astar_visitor
    {
        Search *s;
        explicit AStar(Search *p) : s(p)
        {
        }
        void discover_vertex(Vertex v, const LazyGraph &) const
        {
            s->discover(v);
        }
        void examine_vertex(Vertex v, const LazyGraph &) const
        {
            s->expand(v);
        }
        void examine_edge(const Edge &e, const LazyGraph &) const
        {
            s->g.examine(e);
        }
        void edge_relaxed(const Edge &e, const LazyGraph &) const
        {
            s->pred_edge[e.to] = e;
        }
    };

    struct Heuristic
    {
        const Search *s;
        double operator()(Vertex v) const
        {
            return s->h(v);
        }
    };

    cat89_status result(cat89_graph_outcome outcome, Vertex goal,
                        const cat89_allocator *allocator,
                        cat89_graph_result **out) const
    {
        std::vector<cat89_graph_step> path;
        Vertex start = goal;
        double cost = 0;
        const bool found =
            outcome == CAT89_GRAPH_FEASIBLE || outcome == CAT89_GRAPH_OPTIMAL;
        if (found)
        {
            while (true)
            {
                const auto it = pred_edge.find(start);
                if (it == pred_edge.end() || it->second.artificial)
                    break;
                if (path.size() >= g.ids.size())
                    throw Failure{CAT89_CALLBACK};
                path.push_back(step(it->second));
                start = it->second.from;
            }
            std::reverse(path.begin(), path.end());
            for (const auto &p : path)
                cost = Add{}(cost, g.weighted ? p.arc.cost : 1.0);
        }
        std::vector<cat89_graph_record> records;
        records.reserve(order.size());
        for (Vertex v : order)
        {
            cat89_graph_record r{};
            r.vertex = g.external(v);
            const auto it = pred_edge.find(v);
            if (it != pred_edge.end() && !it->second.artificial)
            {
                r.has_predecessor = 1;
                r.predecessor = step(it->second);
            }
            r.distance = distances.at(v);
            records.push_back(r);
        }
        cat89_graph_result *r = nullptr;
        const cat89_status status =
            cat89_graph_result_new(records.size(), path.size(), allocator, &r);
        if (status != CAT89_OK)
            return status;
        r->outcome = outcome;
        r->discovered = g.ids.size();
        r->expanded = g.expanded;
        r->generated_edges = g.generated;
        r->examined_edges = g.examined;
        if (found)
        {
            r->start = g.external(start);
            r->goal = g.external(goal);
            r->cost = cost;
        }
        if (!records.empty())
            std::copy(records.begin(), records.end(), r->records);
        if (!path.empty())
            std::copy(path.begin(), path.end(), r->path);
        *out = r;
        return CAT89_OK;
    }
};

using Directed =
    boost::adjacency_list<boost::vecS, boost::vecS, boost::directedS>;
using Undirected =
    boost::adjacency_list<boost::vecS, boost::vecS, boost::undirectedS>;

/* Build a structural graph only for algorithms requiring all vertices.
 * Search never constructs this eager representation. */
cat89_status analyze(const cat89_graph_view *view, cat89_graph_analysis kind,
                     const cat89_graph_options *options,
                     const cat89_allocator *allocator,
                     cat89_graph_analysis_result **out)
{
    LazyGraph g(view, options, false);
    std::vector<std::size_t> values;
    std::size_t components = 0;
    bool cyclic = false;
    cat89_graph_outcome outcome = CAT89_GRAPH_COMPLETE;
    try
    {
        for (std::size_t i = 0; i < view->vertices; ++i)
            g.intern(i);
        if (kind == CAT89_GRAPH_COMPONENTS)
        {
            Undirected graph(view->vertices);
            for (Vertex v = 1; v <= view->vertices; ++v)
            {
                g.expand(v);
                for (const auto &e : g.load(v))
                {
                    g.examine(e);
                    boost::add_edge(e.from - 1, e.to - 1, graph);
                }
            }
            values.resize(view->vertices);
            if (!values.empty())
                components = boost::connected_components(
                    graph, boost::make_iterator_property_map(
                               values.begin(),
                               boost::get(boost::vertex_index, graph)));
        }
        else
        {
            Directed graph(view->vertices);
            for (Vertex v = 1; v <= view->vertices; ++v)
            {
                g.expand(v);
                for (const auto &e : g.load(v))
                {
                    g.examine(e);
                    boost::add_edge(e.from - 1, e.to - 1, graph);
                }
            }
            if (kind == CAT89_GRAPH_TOPOLOGICAL)
            {
                try
                {
                    boost::topological_sort(graph, std::back_inserter(values));
                    std::reverse(values.begin(), values.end());
                }
                catch (const boost::not_a_dag &)
                {
                    cyclic = true;
                    values.clear();
                }
            }
            else
            {
                values.resize(view->vertices);
                if (!values.empty())
                    components = boost::strong_components(
                        graph, boost::make_iterator_property_map(
                                   values.begin(),
                                   boost::get(boost::vertex_index, graph)));
            }
        }
        g.poll();
    }
    catch (const Stop &stop)
    {
        outcome = stop.outcome;
        values.clear();
        components = 0;
        cyclic = false;
    }
    cat89_graph_analysis_result *r = nullptr;
    const cat89_status status =
        cat89_graph_analysis_result_new(values.size(), allocator, &r);
    if (status != CAT89_OK)
        return status;
    r->outcome = outcome;
    r->cyclic = cyclic ? 1 : 0;
    r->components = components;
    if (!values.empty())
        std::copy(values.begin(), values.end(), r->values);
    *out = r;
    return CAT89_OK;
}
} // namespace cat89_graph_detail

extern "C" cat89_status cat89_graph_boost_search(
    void *ctx, const cat89_graph_view *view, const cat89_graph_query *query,
    const cat89_graph_options *options, const cat89_allocator *allocator,
    cat89_graph_result **out)
{
    using namespace cat89_graph_detail;
    if (!out)
        return CAT89_INVALID;
    *out = nullptr;
    if (ctx || !view || !view->successors || !query || !options ||
        !query->sources || query->source_count == 0 ||
        query->algorithm < CAT89_GRAPH_BFS ||
        query->algorithm > CAT89_GRAPH_MULTI_SOURCE ||
        (query->algorithm != CAT89_GRAPH_MULTI_SOURCE &&
         query->source_count != 1) ||
        (query->algorithm == CAT89_GRAPH_ASTAR && !query->goal) ||
        (query->algorithm != CAT89_GRAPH_ASTAR && query->heuristic))
        return CAT89_INVALID;
    if (options->max_memory)
        return CAT89_NOT_SUPPORTED;
    try
    {
        LazyGraph g(view, options,
                    query->algorithm != CAT89_GRAPH_BFS &&
                        query->algorithm != CAT89_GRAPH_DFS);
        Search search(g, *query);
        cat89_graph_outcome outcome =
            query->goal ? CAT89_GRAPH_UNREACHABLE : CAT89_GRAPH_COMPLETE;
        Vertex goal = 0;
        try
        {
            search.run();
        }
        catch (const Goal &hit)
        {
            goal = hit.vertex;
            outcome = query->algorithm == CAT89_GRAPH_DFS ||
                              (query->algorithm == CAT89_GRAPH_ASTAR &&
                               query->heuristic && !query->heuristic_admissible)
                          ? CAT89_GRAPH_FEASIBLE
                          : CAT89_GRAPH_OPTIMAL;
        }
        catch (const Stop &stop)
        {
            outcome = stop.outcome;
        }
        return search.result(outcome, goal, allocator, out);
    }
    catch (const Failure &failure)
    {
        return failure.status;
    }
    catch (const std::bad_alloc &)
    {
        return CAT89_NOMEM;
    }
    catch (const boost::negative_edge &)
    {
        return CAT89_DOMAIN;
    }
    catch (...)
    {
        return CAT89_CALLBACK;
    }
}

extern "C" cat89_status cat89_graph_boost_analyze(
    void *ctx, const cat89_graph_view *view, cat89_graph_analysis analysis,
    const cat89_graph_options *options, const cat89_allocator *allocator,
    cat89_graph_analysis_result **out)
{
    using namespace cat89_graph_detail;
    if (!out)
        return CAT89_INVALID;
    *out = nullptr;
    if (ctx || !view || !view->successors || !options ||
        analysis < CAT89_GRAPH_TOPOLOGICAL || analysis > CAT89_GRAPH_SCC)
        return CAT89_INVALID;
    if (!view->finite || options->max_memory)
        return CAT89_NOT_SUPPORTED;
    try
    {
        return analyze(view, analysis, options, allocator, out);
    }
    catch (const Failure &failure)
    {
        return failure.status;
    }
    catch (const std::bad_alloc &)
    {
        return CAT89_NOMEM;
    }
    catch (...)
    {
        return CAT89_CALLBACK;
    }
}

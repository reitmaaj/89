#include <cat89/game_search_openspiel.h>

#include "open_spiel/algorithms/mcts.h"
#include "open_spiel/algorithms/minimax.h"
#include <climits>
#include <cmath>
#include <cstring>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using namespace open_spiel;

void check(cat89_status status)
{
    if (status != CAT89_OK)
        throw status;
}

using StatePtr = std::shared_ptr<const cat89_game_state>;

StatePtr own(const cat89_game *g, cat89_game_state *s)
{
    if (!s)
        throw CAT89_CALLBACK;
    return StatePtr(s, [g](const cat89_game_state *p)
                    { g->release(g->ctx, const_cast<cat89_game_state *>(p)); });
}

GameType type(const cat89_game *g)
{
    GameType t{};
    t.short_name = "cat89";
    t.long_name = "libcat89 callback game";
    t.dynamics = GameType::Dynamics::kSequential;
    t.chance_mode = GameType::ChanceMode::kDeterministic;
    t.information = GameType::Information::kPerfectInformation;
    t.utility = g->zero_sum ? GameType::Utility::kZeroSum
                            : GameType::Utility::kGeneralSum;
    t.reward_model = GameType::RewardModel::kTerminal;
    t.max_num_players = t.min_num_players = static_cast<int>(g->player_count);
    t.default_loadable = false;
    return t;
}

class AdapterGame final : public Game
{
  public:
    const cat89_game *model;
    explicit AdapterGame(const cat89_game *g) : Game(type(g), {}), model(g)
    {
    }
    int NumDistinctActions() const override
    {
        return static_cast<int>(model->action_count);
    }
    int NumPlayers() const override
    {
        return static_cast<int>(model->player_count);
    }
    int MaxGameLength() const override
    {
        return static_cast<int>(model->max_length);
    }
    double MinUtility() const override
    {
        return model->min_utility;
    }
    double MaxUtility() const override
    {
        return model->max_utility;
    }
    absl::optional<double> UtilitySum() const override
    {
        return model->zero_sum ? absl::optional<double>(0.0) : absl::nullopt;
    }
    std::unique_ptr<State> NewInitialState() const override;
};

class AdapterState final : public State
{
    const cat89_game *model_;
    StatePtr state_;
    size_t steps_;

  public:
    AdapterState(std::shared_ptr<const Game> g, const cat89_game *model,
                 StatePtr state)
        : State(std::move(g)), model_(model), state_(std::move(state)),
          steps_(0)
    {
    }
    const cat89_game_state *raw() const
    {
        return state_.get();
    }
    Player CurrentPlayer() const override
    {
        size_t p = 0;
        check(cat89_game_player(model_, raw(), &p));
        return p == model_->player_count ? kTerminalPlayerId
                                         : static_cast<Player>(p);
    }
    bool IsTerminal() const override
    {
        return CurrentPlayer() == kTerminalPlayerId;
    }
    std::vector<Action> LegalActions() const override
    {
        size_t n = 0, count = 0;
        check(cat89_game_actions(model_, raw(), nullptr, 0, &n));
        std::vector<cat89_game_action> ids(n);
        check(cat89_game_actions(model_, raw(), ids.data(), n, &count));
        if (count != n)
            throw CAT89_CALLBACK;
        return std::vector<Action>(ids.begin(), ids.end());
    }
    std::string ActionToString(Player, Action a) const override
    {
        return std::to_string(a);
    }
    std::string ToString() const override
    {
        return HistoryString();
    }
    std::unique_ptr<State> Clone() const override
    {
        return std::make_unique<AdapterState>(*this);
    }
    std::vector<double> Returns() const override
    {
        std::vector<double> values(model_->player_count, 0.0);
        if (IsTerminal())
            check(cat89_game_returns(model_, raw(), values.data(),
                                     values.size()));
        return values;
    }

  protected:
    void DoApplyAction(Action a) override
    {
        if (a < 0 || static_cast<size_t>(a) >= model_->action_count ||
            steps_ >= model_->max_length)
            throw CAT89_DOMAIN;
        cat89_game_state *s = nullptr;
        check(cat89_game_child(model_, raw(), static_cast<size_t>(a), &s));
        state_ = own(model_, s);
        ++steps_;
        if (steps_ == model_->max_length && !IsTerminal())
            throw CAT89_CALLBACK;
    }
};

std::unique_ptr<State> AdapterGame::NewInitialState() const
{
    cat89_game_state *s = nullptr;
    check(model->initial(model->ctx, &s));
    return std::make_unique<AdapterState>(shared_from_this(), model,
                                          own(model, s));
}

std::vector<double> evaluate(const cat89_game_search_problem *p, const State &s)
{
    std::vector<double> v(p->game->player_count);
    check(cat89_game_search_evaluate(
        p, static_cast<const AdapterState &>(s).raw(), v.data(), v.size()));
    return v;
}

class AdapterEvaluator final : public algorithms::Evaluator
{
    const cat89_game_search_problem *problem_;

  public:
    explicit AdapterEvaluator(const cat89_game_search_problem *p) : problem_(p)
    {
    }
    std::vector<double> Evaluate(const State &s) override
    {
        return evaluate(problem_, s);
    }
    ActionsAndProbs Prior(const State &s) override
    {
        ActionsAndProbs out;
        auto actions = s.LegalActions();
        if (!actions.empty())
        {
            std::vector<cat89_game_action> ids(actions.begin(), actions.end());
            std::vector<double> probabilities(ids.size());
            check(cat89_game_search_prior(
                problem_, static_cast<const AdapterState &>(s).raw(),
                ids.data(), ids.size(), probabilities.data()));
            for (size_t i = 0; i < ids.size(); ++i)
                out.emplace_back(actions[i], probabilities[i]);
        }
        return out;
    }
};

cat89_status run(void *ctx, const cat89_game_search_problem *p,
                 const cat89_game_search_options *o,
                 cat89_game_search_result *r, bool mcts)
{
    if (!r)
        return CAT89_INVALID;
    std::memset(r, 0, sizeof(*r));
    if (ctx || !p || !p->root || !p->evaluate || !o)
        return CAT89_INVALID;
    try
    {
        check(cat89_game_validate(p->game));
        auto g = p->game;
        if (g->player_count > INT_MAX || g->action_count > INT_MAX ||
            g->max_length > INT_MAX || o->node_limit)
            return CAT89_NOT_SUPPORTED;
        if ((o->mcts_puct != 0 && o->mcts_puct != 1) ||
            !std::isfinite(o->mcts_exploration) || o->mcts_exploration < 0)
            return CAT89_DOMAIN;
        if (mcts)
        {
            if (o->depth)
                return CAT89_NOT_SUPPORTED;
            if (o->simulations < 2 || o->simulations > INT_MAX ||
                o->seed > INT_MAX)
                return CAT89_DOMAIN;
        }
        else
        {
            if (g->player_count != 2 || !g->zero_sum || o->simulations ||
                o->seed || o->mcts_puct || o->mcts_exploration != 0.0)
                return CAT89_NOT_SUPPORTED;
            if (!o->depth || o->depth > 128)
                return CAT89_DOMAIN;
        }
        auto game = std::make_shared<AdapterGame>(g);
        AdapterState root(game, g,
                          StatePtr(p->root, [](const cat89_game_state *) {}));
        if (root.IsTerminal())
            return CAT89_NOT_FOUND;
        auto player = root.CurrentPlayer();
        Action action;
        double value;
        bool exact = false;
        size_t simulations = 0;
        if (mcts)
        {
            auto evaluator = std::make_shared<AdapterEvaluator>(p);
            double exploration =
                o->mcts_exploration > 0 ? o->mcts_exploration : std::sqrt(2.0);
            algorithms::MCTSBot bot(
                *game, evaluator, exploration, static_cast<int>(o->simulations),
                64, false, static_cast<int>(o->seed), false,
                o->mcts_puct ? algorithms::ChildSelectionPolicy::PUCT
                             : algorithms::ChildSelectionPolicy::UCT);
            auto tree = bot.MCTSearch(root);
            if (tree->children.empty())
                return CAT89_CALLBACK;
            const auto &best = tree->BestChild();
            if (!best.explore_count)
                return CAT89_CALLBACK;
            action = best.action;
            value = best.total_reward / best.explore_count;
            simulations = static_cast<size_t>(tree->explore_count);
        }
        else
        {
            bool cutoff = false;
            auto result = algorithms::AlphaBetaSearch(
                *game, &root,
                [p, player, &cutoff](const State &s)
                {
                    cutoff = true;
                    return evaluate(p, s).at(static_cast<size_t>(player));
                },
                static_cast<int>(o->depth), player, false);
            action = result.second;
            value = result.first;
            exact = !cutoff;
        }
        if (action < 0 || static_cast<size_t>(action) >= g->action_count ||
            !(value >= g->min_utility && value <= g->max_utility))
            return CAT89_CALLBACK;
        r->action = static_cast<cat89_game_action>(action);
        r->value = value;
        r->has_value = 1;
        r->exact = exact ? 1 : 0;
        r->has_simulations = mcts ? 1 : 0;
        r->simulations = simulations;
        return CAT89_OK;
    }
    catch (cat89_status status)
    {
        return status;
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
} // namespace

extern "C" cat89_status cat89_game_search_openspiel_alphabeta(
    void *ctx, const cat89_game_search_problem *p,
    const cat89_game_search_options *o, cat89_game_search_result *r)
{
    return run(ctx, p, o, r, false);
}

extern "C" cat89_status
cat89_game_search_openspiel_mcts(void *ctx, const cat89_game_search_problem *p,
                                 const cat89_game_search_options *o,
                                 cat89_game_search_result *r)
{
    return run(ctx, p, o, r, true);
}

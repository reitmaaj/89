#include <pmr89.h>

#include <stdio.h>
#include <stdlib.h>

#define N(a) (sizeof(a) / sizeof((a)[0]))

enum predicate { AT, PORTABLE, OWNS, HUNGRY, EDIBLE, SATISFIED, CHARACTER };
enum symbol { PLAYER, HALL, APPLE, BREAD };

static const char *names[] = { "player", "hall", "apple", "bread" };
static const pmr89_term pl[] = { PLAYER, HALL };
static const pmr89_term al[] = { APPLE, HALL };
static const pmr89_term bl[] = { BREAD, HALL };
static const pmr89_term player[] = { PLAYER };
static const pmr89_term apple[] = { APPLE };
static const pmr89_term bread[] = { BREAD };
static const pmr89_term p[] = { -1 };
static const pmr89_term i[] = { -2 };
static const pmr89_term p_l[] = { -1, -3 };
static const pmr89_term i_l[] = { -2, -3 };
static const pmr89_term p_i[] = { -1, -2 };

static const pmr89_atom take_lhs[] = {
    { CHARACTER, 1, p }, { AT, 2, p_l }, { AT, 2, i_l }, { PORTABLE, 1, i }
};
static const pmr89_atom take_rhs[] = {
    { CHARACTER, 1, p }, { AT, 2, p_l }, { OWNS, 2, p_i }, { PORTABLE, 1, i }
};
static const pmr89_atom eat_lhs[] = {
    { HUNGRY, 1, p }, { OWNS, 2, p_i }, { EDIBLE, 1, i }
};
static const pmr89_atom eat_rhs[] = { { SATISFIED, 1, p }, { EDIBLE, 1, i } };
static const pmr89_rule rules[] = {
    { 3, take_lhs, N(take_lhs), take_rhs, N(take_rhs) },
    { 2, eat_lhs, N(eat_lhs), eat_rhs, N(eat_rhs) }
};
static const char *verbs[] = { "take", "eat" };
static const pmr89_fact initial[] = {
    { { AT, 2, pl }, 1 }, { { AT, 2, al }, 1 }, { { AT, 2, bl }, 1 },
    { { CHARACTER, 1, player }, 1 }, { { HUNGRY, 1, player }, 1 },
    { { PORTABLE, 1, apple }, 1 }, { { PORTABLE, 1, bread }, 1 },
    { { EDIBLE, 1, apple }, 1 }, { { EDIBLE, 1, bread }, 1 }
};

/* The example enumerates twice instead of storing an unbounded action list. */
struct menu
{
    const pmr89_state *state;
    size_t number;
    size_t choice;
    size_t rule_index;
    pmr89_state *next;
};

static pmr89_status option(void *context, const pmr89_instance *action)
{
    struct menu *m;
    pmr89_status status;

    m = context;
    if (action->binding[0] != PLAYER)
    {
        return PMR89_OK;
    }
    ++m->number;
    if (m->choice == 0)
    {
        printf("%lu. %s %s\n", (unsigned long)m->number,
               verbs[m->rule_index], names[action->binding[1]]);
    }
    else if (m->number == m->choice)
    {
        status = pmr89_apply(m->state, action, 1, &m->next);
        return status == PMR89_OK ? PMR89_END : status;
    }
    return PMR89_OK;
}

static pmr89_status enumerate(struct menu *m)
{
    pmr89_status status;

    m->number = 0;
    for (m->rule_index = 0; m->rule_index < N(rules); ++m->rule_index)
    {
        status = pmr89_match(m->state, &rules[m->rule_index], option, m);
        if (status != PMR89_OK)
        {
            return status;
        }
    }
    return PMR89_OK;
}

int main(void)
{
    struct menu m;
    pmr89_state *state;
    pmr89_status status;
    unsigned long choice;
    char line[80];
    char *end;
    int result;

    status = pmr89_state_new(initial, N(initial), &state);
    if (status != PMR89_OK)
    {
        return EXIT_FAILURE;
    }
    result = EXIT_SUCCESS;
    puts("You are hungry. An apple and bread lie in the hall.");
    for (;;)
    {
        m.state = state;
        m.choice = 0;
        status = enumerate(&m);
        if (status != PMR89_OK)
        {
            result = EXIT_FAILURE;
            break;
        }
        if (m.number == 0)
        {
            puts("No further actions.");
            break;
        }
        printf("Choose (0 quits): ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }
        choice = strtoul(line, &end, 10);
        if (end == line || (*end != '\n' && *end != '\0') || choice > m.number)
        {
            puts("Invalid choice.");
            continue;
        }
        if (choice == 0)
        {
            break;
        }
        m.choice = (size_t)choice;
        status = enumerate(&m);
        if (status != PMR89_END)
        {
            result = EXIT_FAILURE;
            break;
        }
        pmr89_state_free(state);
        state = m.next;
    }
    pmr89_state_free(state);
    return result;
}

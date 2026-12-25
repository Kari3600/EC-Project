NAME = "lab10"

RUNS = 20
TIME_LIMIT = 2500   # the same time limit as in labs 7 and 9
POPULATION_SIZE = 20

# Best results of the previous labs (lab 9 report, same machine and time limit):
#   Instance A: best average 71 525 (HEA, operator 1), best result 71 484
#   Instance B: best average 48 278 (ILS),             best result 48 149


def generate():
    yield ("Own method: HEA with recombination and random-moves perturbation", [[
        [],
        ("RandomSolver", {"seed": seed}),
        ("HEAOwn", {
            "seed": seed,
            "populationSize": POPULATION_SIZE,
            "timeMs": TIME_LIMIT,
            "recombinator": "commonSubpaths",
            "localSearch": "ListOfMovesSolver",
            "localSearchAfter": "true",
        }),
    ] for seed in range(RUNS)])


def measurements():
    # no extra statistics: generate_tables.py prints the objective and running time tables
    return []

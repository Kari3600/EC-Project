NAME = "lab9"

RUNS = 20
TIME_LIMIT = 2500   # same as ILS/LNS in lab 7: the average running time of MSLS on the machine used
POPULATION_SIZE = 20
REPAIRER = "GreedyCycle_2regret --alpha 0.5"   # the same repair heuristic as in LNS

# MSLS, ILS and the best LNS configuration from lab 7 are rerun with the same parameters, so that
# all methods compared in the report run on the same machine with the same time limit.
# Every run passes its own seed to the randomized method.


def generate():
    yield ("Multiple starts Local Search", [[
        [],
        ("MSLS", {"seed": seed, "iterations": 400, "localSearch": "ListOfMovesSolver"}),
    ] for seed in range(RUNS)])
    yield ("Iterative Local Search", [[
        [],
        ("RandomSolver", {"seed": seed}),
        ("ILS", {"seed": seed, "perturbation": "randomMoves", "strength": 16,
                 "localSearch": "ListOfMovesSolver", "timeMs": TIME_LIMIT}),
    ] for seed in range(RUNS)])
    yield ("Large Neighborhood Search, 5 random chains destroyer, local search postprocessor", [[
        [],
        ("RandomSolver", {"seed": seed}),
        ("ListOfMovesSolver", {}),
        ("LNS", {"seed": seed, "timeMs": TIME_LIMIT, "discardPercent": 0.3,
                 "destroyer": "randomChain --chainCount 5", "repairer": REPAIRER,
                 "postprocessor": "ListOfMovesSolver"}),
    ] for seed in range(RUNS)])

    configurations = [
        ("operator 1, local search", "commonSubpaths", True),
        ("operator 2, local search", f'preserveParent --repairer "{REPAIRER}"', True),
        ("operator 2, no local search", f'preserveParent --repairer "{REPAIRER}"', False),
    ]
    for label, recombinator, local_search_after in configurations:
        yield (
            f"Hybrid evolutionary algorithm, {label}",
            [
                [
                    [],
                    ("RandomSolver", {"seed": seed}),
                    ("HEA", {
                        "seed": seed,
                        "populationSize": POPULATION_SIZE,
                        "timeMs": TIME_LIMIT,
                        "recombinator": recombinator,
                        "localSearch": "ListOfMovesSolver",
                        "localSearchAfter": str(local_search_after).lower(),
                    }),
                ]
                for seed in range(RUNS)
            ],
        )


def _hea(key):
    # statistic printed only by HEA (None for the other methods, which skips their row)
    return lambda d: d.get(key) if "accepted" in d else None


def _thousands(v):
    return f"{v:,}".replace(",", "\\,")


def measurements():
    # ILS and LNS: the first entry of the trace is the starting solution, every later one is one
    # iteration; HEA: one iteration = one offspring
    yield ("Iterations of the main loop",
           lambda d: len(d["trace"]) - 1 if "trace" in d else _hea("iterations")(d),
           _thousands)
    yield ("HEA: offspring rejected as copies", _hea("duplicates"), _thousands)
    yield ("HEA: offspring added to the population", _hea("accepted"), _thousands)
    yield ("HEA: average common nodes in the final population", _hea("avgCommonNodes"), str)
    yield ("HEA: average common edges in the final population", _hea("avgCommonEdges"), str)

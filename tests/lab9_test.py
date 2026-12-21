NAME = "lab9"

RUNS = 20
TIME_LIMIT = 1500


def generate():
    configurations = [
        ("operator 1", "commonSubpaths"),
        ("operator 2", 'preserveParent --repairer "GreedyCycle_2regret --alpha 0.5"'),
    ]
    for label, recombinator in configurations:
        yield (
            f"Hybrid evolutionary algorithm, {label}",
            [
                [
                    [],
                    ("RandomSolver", {"seed": seed}),
                    ("HEA", {
                        "seed": seed,
                        "populationSize": 20,
                        "timeMs": TIME_LIMIT,
                        "recombinator": recombinator,
                        "localSearch": "ListOfMovesSolver"
                    }),
                ]
                for seed in range(RUNS)
            ],
        )


def measurements():
    yield ("Population iterations", lambda d: d.get("iterations"),
           lambda v: f"{v:,}".replace(",", "\\,"))

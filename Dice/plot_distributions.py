import csv
import math
from collections import defaultdict
import matplotlib.pyplot as plt


DISTRIBUTION_THEORY: dict[int, str] = {
    1: "Дискретное равномерное",
    2: "Дискретное треугольное",
    3: "Колоколообразное (ЦПТ, ≈ нормальное)",
}


def exact_distribution(n_dice: int, sides: int) -> dict[int, float]:
    """Точное дискретное распределение суммы n_dice костей с sides гранями."""
    dist: dict[int, float] = {0: 1.0}
    p = 1.0 / sides
    for _ in range(n_dice):
        next_dist: dict[int, float] = defaultdict(float)
        for total, prob in dist.items():
            for face in range(1, sides + 1):
                next_dist[total + face] += prob * p
        dist = dict(next_dist)
    return dist


def normal_pdf(x: float, mu: float, sigma: float) -> float:
    """Плотность нормального распределения N(mu, sigma^2)."""
    coeff = 1.0 / (sigma * math.sqrt(2.0 * math.pi))
    exponent = -0.5 * ((x - mu) / sigma) ** 2
    return coeff * math.exp(exponent)


def load_csv(path: str) -> dict[str, tuple[list[int], list[float]]]:
    data: dict[str, tuple[list[int], list[float]]] = {}
    with open(path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            spec = row["spec"]
            if spec not in data:
                data[spec] = ([], [])
            data[spec][0].append(int(row["value"]))
            data[spec][1].append(float(row["probability"]))
    return data


def main() -> None:
    data = load_csv("dice_distributions.csv")
    specs = ["1d6", "2d6", "3d6", "1d10", "2d10", "3d10"]

    fig, axes = plt.subplots(2, 3, figsize=(16, 9))
    fig.suptitle(
        "Распределение вероятностей бросков костей (симуляция C++ и теория)",
        fontsize=14,
        fontweight="bold",
    )

    for ax, spec in zip(axes.flat, specs):
        n_str, sides_str = spec.split("d")
        n_dice, sides = int(n_str), int(sides_str)

        mu = n_dice * (sides + 1) / 2.0
        sigma = math.sqrt(n_dice * (sides**2 - 1) / 12.0)
        theory_label = DISTRIBUTION_THEORY.get(
            n_dice, f"Сумма {n_dice} костей (приближение к нормальному)"
        )

        values, probs = data[spec]
        exact = exact_distribution(n_dice, sides)
        exact_x = sorted(exact.keys())
        exact_y = [exact[x] for x in exact_x]

        ax.bar(
            values,
            probs,
            width=0.8,
            color="#4C78A8",
            alpha=0.85,
            label="Симуляция (C++)",
        )
        ax.plot(
            exact_x,
            exact_y,
            "o-",
            color="#E45756",
            markersize=3.5,
            linewidth=1.3,
            label="Точная теория",
        )

        if n_dice >= 3:
            steps = 200
            x_min, x_max = exact_x[0], exact_x[-1]
            xs = [x_min + (x_max - x_min) * i / steps for i in range(steps + 1)]
            ys = [normal_pdf(x, mu, sigma) for x in xs]
            ax.plot(
                xs,
                ys,
                "--",
                color="#2E7D32",
                linewidth=1.6,
                label=r"Нормальное $\mathcal{N}(\mu, \sigma^2)$",
            )

        ax.set_title(
            f"{spec}: {theory_label}\n" + rf"$\mu = {mu:.1f},\ \sigma = {sigma:.2f}$",
            fontsize=10.5,
            fontweight="bold",
            pad=8,
        )
        ax.set_xlabel("Сумма")
        ax.set_ylabel("Вероятность")
        ax.set_ylim(0, max(exact_y) * 1.35)
        ax.grid(axis="y", linestyle="--", alpha=0.4)
        ax.legend(fontsize=8, loc="upper right")

    plt.tight_layout()
    plt.savefig("dice_distributions.png", dpi=150)
    plt.show()


if __name__ == "__main__":
    main()

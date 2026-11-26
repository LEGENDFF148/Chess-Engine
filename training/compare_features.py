import chess
import numpy as np

def board_to_features(board):

    x = np.zeros(770, dtype=np.float32)

    for square, piece in board.piece_map().items():

        piece_index = piece.piece_type - 1

        if piece.color == chess.BLACK:
            piece_index += 6

        feature_index = piece_index * 64 + square

        x[feature_index] = 1.0

    # Side to move
    if board.turn == chess.WHITE:
        x[768] = 1.0
    else:
        x[769] = 1.0

    return x


import chess
import chess.pgn
import chess.engine

from tqdm import tqdm

STOCKFISH_PATH = "stockfish.exe"

engine = chess.engine.SimpleEngine.popen_uci(
    STOCKFISH_PATH
)

X = []
Y = []

with open("games.pgn") as pgn:

    while True:

        game = chess.pgn.read_game(pgn)

        if game is None:
            break

        board = game.board()

        for move in game.mainline_moves():

            board.push(move)

            if board.is_game_over():
                continue

            info = engine.analyse(
                board,
                chess.engine.Limit(depth=12)
            )

            score = info["score"].white()

            # Skip mate positions initially
            if score.is_mate():
                continue

            cp = score.score()

            features = board_to_features(board)

            X.append(features)

            # Convert centipawns into pawn units
            Y.append(cp / 100.0)

engine.quit()

X = np.array(X, dtype=np.float32)
Y = np.array(Y, dtype=np.float32)

np.savez_compressed(
    "chess_dataset.npz",
    X=X,
    Y=Y
)


import torch
import torch.nn as nn
import torch.nn.functional as F


class ChessNN(nn.Module):

    def __init__(self):

        super().__init__()

        self.fc1 = nn.Linear(770, 256)

        self.fc2 = nn.Linear(256, 32)

        self.output = nn.Linear(32, 1)


    def forward(self, x):

        x = self.fc1(x)

        # NNUE-style clipped activation
        x = torch.clamp(x, 0.0, 1.0)

        x = self.fc2(x)

        x = F.relu(x)

        x = self.output(x)

        return x
    
    optimizer = torch.optim.Adam(
    model.parameters(),
    lr=0.001
)
    
    
    import numpy as np
import torch
import torch.nn as nn

from torch.utils.data import TensorDataset, DataLoader

from model import ChessNN


# DEVICE
device = torch.device(
    "cuda" if torch.cuda.is_available() else "cpu"
)

print("Using:", device)


# LOAD DATA
data = np.load("chess_dataset.npz")

X = torch.tensor(data["X"], dtype=torch.float32)
Y = torch.tensor(data["Y"], dtype=torch.float32).reshape(-1, 1)


# SPLIT
# For the real project, prepare these splits by game.
N = len(X)
split = int(N * 0.8)

X_train, X_val = X[:split], X[split:]
Y_train, Y_val = Y[:split], Y[split:]


# DATALOADER
train_dataset = TensorDataset(X_train, Y_train)
val_dataset = TensorDataset(X_val, Y_val)

train_loader = DataLoader(
    train_dataset,
    batch_size=1024,
    shuffle=True
)

val_loader = DataLoader(
    val_dataset,
    batch_size=1024,
    shuffle=False
)


# MODEL
model = ChessNN().to(device)


# LOSS
criterion = nn.SmoothL1Loss()


# OPTIMIZER
optimizer = torch.optim.AdamW(
    model.parameters(),
    lr=0.001,
    weight_decay=1e-5
)


# TRAINING
EPOCHS = 20

best_val_loss = float("inf")

for epoch in range(EPOCHS):

    model.train()

    train_loss = 0.0

    for xb, yb in train_loader:

        xb = xb.to(device)
        yb = yb.to(device)

        optimizer.zero_grad()

        prediction = model(xb)

        loss = criterion(prediction, yb)

        loss.backward()

        torch.nn.utils.clip_grad_norm_(
            model.parameters(), 1.0
        )

        optimizer.step()

        train_loss += loss.item()

    train_loss /= len(train_loader)


    # VALIDATION
    model.eval()

    val_loss = 0.0

    with torch.no_grad():

        for xb, yb in val_loader:

            xb = xb.to(device)
            yb = yb.to(device)

            prediction = model(xb)

            loss = criterion(prediction, yb)

            val_loss += loss.item()

    val_loss /= len(val_loader)


    print(
        f"Epoch {epoch+1}/{EPOCHS} | "
        f"Train: {train_loss:.5f} | "
        f"Validation: {val_loss:.5f}"
    )


    if val_loss < best_val_loss:

        best_val_loss = val_loss

        torch.save(
            model.state_dict(),
            "best_model.pth"
        )


print("Training complete!")
print("Best validation loss:", best_val_loss)


import torch
import numpy as np

from model import ChessNN


model = ChessNN()

model.load_state_dict(
    torch.load(
        "best_model.pth",
        map_location="cpu"
    )
)

model.eval()


def save_array(f, name, array):

    array = np.asarray(array)

    f.write(f"static const float {name}[] = {{\n")

    flat = array.flatten()

    for i in range(0, len(flat), 8):

        values = ", ".join(
            f"{v:.9g}f" for v in flat[i:i+8]
        )

        f.write("    " + values + ",\n")

    f.write("};\n\n")


with open("chess_weights.h", "w") as f:

    f.write("#pragma once\n\n")

    # First layer: transpose to [770][256]
    save_array(
        f,
        "W1",
        model.fc1.weight.detach().numpy().T
    )

    save_array(
        f,
        "B1",
        model.fc1.bias.detach().numpy()
    )

    save_array(
        f,
        "W2",
        model.fc2.weight.detach().numpy()
    )

    save_array(
        f,
        "B2",
        model.fc2.bias.detach().numpy()
    )

    save_array(
        f,
        "W3",
        model.output.weight.detach().numpy()
    )

    save_array(
        f,
        "B3",
        model.output.bias.detach().numpy()
    )

print("Weights exported!")
-- Users Table: Stores authentication and economy details
CREATE TABLE Users (
    user_id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    coins INT DEFAULT 100, -- Starting coins requirement
    created_at TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_login TIMESTAMP WITH TIME ZONE
);

-- Games Table: Tracks match history and difficulty
CREATE TABLE Games (
    game_id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    user_id UUID NOT NULL,
    difficulty VARCHAR(20) CHECK (difficulty IN ('EASY', 'MEDIUM', 'HARD')),
    status VARCHAR(20) CHECK (status IN ('WON', 'ABANDONED', 'IN_PROGRESS')),
    time_taken_seconds INT,
    played_at TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_user FOREIGN KEY(user_id) REFERENCES Users(user_id) ON DELETE CASCADE
);

-- Economy_Ledger: Audit trail for coins spent on hints/checks or earned by winning
CREATE TABLE Economy_Ledger (
    transaction_id UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    user_id UUID NOT NULL,
    amount INT NOT NULL, -- +20 for win, -10 for hint, -5 for check
    transaction_type VARCHAR(50) CHECK (transaction_type IN ('INITIAL_GRANT', 'WIN_REWARD', 'HINT_PURCHASE', 'CHECK_PURCHASE')),
    created_at TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_user_ledger FOREIGN KEY(user_id) REFERENCES Users(user_id) ON DELETE CASCADE
);

-- Indexes for faster lookups
CREATE INDEX idx_users_username ON Users(username);
CREATE INDEX idx_games_user_id ON Games(user_id);

-- Trigger example: Prevent negative balance
ALTER TABLE Users ADD CONSTRAINT check_positive_coins CHECK (coins >= 0);
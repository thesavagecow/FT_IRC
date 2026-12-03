NAME	= ircserv
BONUS_NAME	= ircbot
CXX	= c++
CXXFLAGS	= -Wall -Wextra -Werror -std=c++98 -MMD -MP -Iinc

SRC_DIR = src
BONUS_DIR = bonus
OBJ_DIR = obj

SRCS	= Server.cpp main.cpp Client.cpp Utils.cpp Replies.cpp Channel.cpp Parser.cpp CommandsA.cpp CommandsB.cpp
OBJ = $(addprefix $(OBJ_DIR)/, $(SRCS:.cpp=.o))

BONUS_SRCS	= Bot.cpp
BONUS_OBJ	= $(addprefix $(OBJ_DIR)/$(BONUS_DIR)/, $(BONUS_SRCS:.cpp=.o))

DEPS = $(OBJ:.o=.d) $(BONUS_OBJ:.o=.d)

all: $(NAME)

$(NAME): $(OBJ) 
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

bonus: $(NAME) $(BONUS_NAME)

$(BONUS_NAME): $(BONUS_OBJ)
	$(CXX) $(CXXFLAGS) $(BONUS_OBJ) -o $(BONUS_NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/$(BONUS_DIR)/%.o: $(BONUS_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)/$(BONUS_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(BONUS_NAME)

re: fclean all

-include $(DEPS)

.PHONY: all bonus clean fclean re
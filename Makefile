NAME	= ircserv
CXX	= c++
CXXFLAGS	= -Wall -Wextra -Werror -std=c++98 -MMD -MP -I inc

SRCS	=	src/Server.cpp \
			src/main.cpp \
			src/Client.cpp \
			src/Utils.cpp \
			src/Replies.cpp \
			src/Channel.cpp \
			src/Parser.cpp \
			src/Command.cpp 

OBJ = $(SRCS:.cpp=.o)
DEPS = $(SRCS:.cpp=.d)

all: $(NAME)

$(NAME): $(OBJ) 
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp	
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
clean:
	rm -f $(OBJ) $(DEPS)

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re
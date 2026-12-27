NAME = ircserv

SRC = main.cpp \
      Server/Server.cpp \
      Client/Client.cpp \
      Parser/Parser.cpp \
      Commands/Commands.cpp \
      Channel/Channel.cpp \
      Channel/ChannelHooks.cpp \
      Channel/Mode.cpp

OBJ = $(SRC:.cpp=.o)

CPP = c++

CPPFLAGS = -Wall -Wextra -Werror -std=c++98

all: $(NAME)

$(NAME): $(OBJ)
	$(CPP) $(CPPFLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp
	$(CPP) $(CPPFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) 

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
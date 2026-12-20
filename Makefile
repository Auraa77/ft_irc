NAME = ircserv

SRC = main.cpp \
      Server/Server.cpp \
      Client/Client.cpp \
      Parser/Parser.cpp \
      Commands/Commands.cpp \
      Channel/Channel.cpp \
      Channel/ChannelHooks.cpp \
      Channel/Mode.cpp

OBJ = $(SRC:%.cpp=obj/%.o)

CPP = c++

CPPFLAGS = -Wall -Wextra -Werror -std=c++98

all: $(NAME)

$(NAME): $(OBJ)
	$(CPP) $(CPPFLAGS) $(OBJ) -o $(NAME)

obj/%.o: %.cpp
	@mkdir -p $(@D)
	$(CPP) $(CPPFLAGS) -I. -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

clean:
	rm -rf obj

fclean: clean
	rm -f $(NAME)

re: fclean
	$(MAKE) all

.PHONY: all clean fclean re

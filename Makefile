NAME := webserv
CXX := c++ -std=c++98
RM := rm -rf

HEADERS_DIR = inc/
SRC_DIR := src/

CGI_DIR := $(SRC_DIR)/cgi/
CONFIG_DIR := $(SRC_DIR)/config/
SERVER_DIR := $(SRC_DIR)/server/
REQUEST_DIR := $(SRC_DIR)/request/
WEBSERV_DIR := $(SRC_DIR)/webserv/
RESPONSE_DIR := $(SRC_DIR)/response/

CGI_SRCS = \
	cgi.cpp \

CONFIG_SRCS = \
	check_directives.cpp \
	check_utils.cpp \
	GlobalConfig.cpp \
	LocationConfig.cpp \
	ServerConfig.cpp \
	store_directives.cpp \

REQUEST_SRCS = \
	Request.cpp \
	Request_utils.cpp \

RESPONSE_SRCS = \
	Response_cookies.cpp \
	Response_cgi.cpp \
	Response_utils.cpp \
	Response.cpp \

SERVER_SRCS = \
	Client_utils.cpp \
	Client.cpp \
	Server.cpp \
	Server_utils.cpp \

WEBSERV_SRCS = \
	main.cpp \
	webserv_utils.cpp \

SRC = \
	$(addprefix $(CGI_DIR), $(CGI_SRCS)) \
	$(addprefix $(CONFIG_DIR), $(CONFIG_SRCS)) \
	$(addprefix $(SERVER_DIR), $(SERVER_SRCS)) \
	$(addprefix $(REQUEST_DIR), $(REQUEST_SRCS)) \
	$(addprefix $(WEBSERV_DIR), $(WEBSERV_SRCS)) \
	$(addprefix $(RESPONSE_DIR), $(RESPONSE_SRCS)) \

OBJ := $(SRC:.cpp=.o)
DEPS := $(OBJ:.o=.d)

COLOR_GREEN = \033[38;5;84m
COLOR_PURPLE = \033[95m
RESET_COLOR = \033[0m

all: $(NAME)

$(NAME): $(OBJ)
	@echo "${COLOR_PURPLE}Compiling ${NAME}...${RESET_COLOR}"
	${CXX} $^ -g -o ${NAME} -I ${HEADERS_DIR}
	@echo "${COLOR_PURPLE}${NAME} has been successfully compiled.${RESET_COLOR}"

%.o: %.cpp
	$(CXX) -I $(HEADERS_DIR) -MMD -MP -c $< -o $@

clean:
	@echo "$(COLOR_GREEN)Deleting object files...$(RESET_COLOR)"
	$(RM) $(OBJ) $(DEPS)
	@echo "$(COLOR_GREEN)Object files have been cleaned up successfully.$(RESET_COLOR)"

fclean: clean
	@echo "$(COLOR_GREEN)Deleting executables...$(RESET_COLOR)"
	$(RM) $(NAME)
	@echo "${COLOR_GREEN}All executables and objects have been cleaned up successfully.${RESET_COLOR}"

re: fclean all

.PHONY: all clean fclean re 
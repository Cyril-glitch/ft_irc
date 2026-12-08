/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Commandhandler.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/26 13:18:25 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 12:23:11 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandHandler.hpp"
#include "../inc/Server.hpp"
#include "../inc/Replies.hpp"
#include "../inc/CommandUtils.hpp"
#include <cstdlib>

CommandHandler::CommandHandler()
{
	_cmds["PASS"] = &CommandHandler::handlePass;
	_cmds["NICK"] = &CommandHandler::handleNick;
	_cmds["USER"] = &CommandHandler::handleUser;
	_cmds["JOIN"] = &CommandHandler::handleJoin;
	_cmds["PART"] = &CommandHandler::handlePart;
	_cmds["PRIVMSG"] = &CommandHandler::handlePrivmsg;
	_cmds["KICK"] = &CommandHandler::handleKick;
	_cmds["INVITE"] = &CommandHandler::handleInvite;
	_cmds["TOPIC"] = &CommandHandler::handleTopic;
	_cmds["MODE"] = &CommandHandler::handleMode;
	_cmds["PING"] = &CommandHandler::handlePing;
	_cmds["WHO"] = &CommandHandler::handleWho;
}

CommandHandler::CommandHandler(const CommandHandler &src) : _msg(src._msg), _cmds(src._cmds)
{
}

CommandHandler::~CommandHandler()
{
}

CommandHandler &CommandHandler::operator=(const CommandHandler &rhs)
{
	if (this != &rhs)
	{
		_msg = rhs._msg;
		_cmds = rhs._cmds;
	}
	return *this;
}

t_msg CommandHandler::parse(const std::string &input)
{
	t_msg msg;
	size_t space = input.find(' ');
	
	if (space == std::string::npos)
	{
		msg.command = input;
		msg.params = "";
	}
	else
	{
		msg.command = input.substr(0, space);
		msg.params = input.substr(space + 1);
	}
	for (size_t i = 0; i < msg.command.size(); i++)
		msg.command[i] = std::toupper(msg.command[i]);
	return msg;
}
	
void CommandHandler::execute(Server& server, Client& client, const std::string &input)
{
	if (input.empty())
		return;
	t_msg msg = parse(input);
	if (msg.command == "CAP")
		return;
	if (!client.isRegistered() && msg.command != "PASS" && msg.command != "NICK" && msg.command != "USER")
	{
		sendError(client, ERR_NOTREGISTERED, ":You have not registered");
		return;
	}
	if (msg.command == "QUIT")
	{
		handleQuit(server, client, msg);
		return;
	}
	std::map<std::string, CommandFunc>::iterator it = _cmds.find(msg.command);
	if (it == _cmds.end())
	{
		sendError(client, ERR_UNKNOWNCOMMAND, msg.command + " :Unknown command");
		return;
	}
	bool wasRegistered = client.isRegistered();
	(this->*(it->second))(server, client, msg);
	if (!wasRegistered && client.isRegistered())
		client.addToReceptionBuffer(":ircserv 001 " + client.get_nickname() + " :Welcome to the IRC Network\r\n");
}
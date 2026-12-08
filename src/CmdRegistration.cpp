/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CmdRegistration.cpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:48:30 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 11:59:50 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandHandler.hpp"
#include "../inc/Server.hpp"
#include "../inc/Replies.hpp"
#include "../inc/CommandUtils.hpp"
#include <cstdlib>

void CommandHandler::handlePass(Server& server, Client& client, const t_msg &msg)
{
	if (client.isRegistered())
	{
		sendError(client, ERR_ALREADYREGISTERED, ":You may not reregister");
		return;
	}
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "PASS :Not enough parameters");
		return;
	}
	if (server.getPassword() != msg.params)
	{
		sendError(client, ERR_PASSWDMISMATCH, ":Password incorrect");
		return;
	}		
	client.set_password(msg.params);
	client.setPassValid(true);
}

void CommandHandler::handleNick(Server& server, Client& client, const t_msg &msg)
{	
	if (msg.params == "")
	{
		sendError(client, ERR_NONICKNAMEGIVEN, ":No nickname given");
		return;
	}
	if(!server.isValideNickname(msg.params))
	{
		sendError(client, ERR_ERRONEUSNICKNAME, msg.params + " :Erroneous nickname");
		return;
	}	
	if (server.isNickInUse(msg.params))
	{
		sendError(client, ERR_NICKNAMEINUSE, msg.params + " :Nickname is already in use");
		return;
	}
	//informe les autres users d'un changement de nickname
	if (client.isRegistered())
	{
		std::string oldNick = client.get_nickname();
		client.set_nickname(msg.params);	
		server.broadcastToChannels(client.get_fd(), &client, oldNick, msg.params);
		client.addToReceptionBuffer(":" + oldNick + " NICK :" + msg.params + "\r\n");
	}
	else
		client.set_nickname(msg.params);
}

void CommandHandler::handleUser(Server& server, Client& client, const t_msg &msg)
{	
	(void)server;
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "USER :Not enough parameters");
		return;
	}
	if (client.isRegistered())
	{
		sendError(client, ERR_ALREADYREGISTERED, ":You may not reregister");
		return;
	}

	size_t space = msg.params.find(" ");
	size_t colon = msg.params.find(":");
	std::string username = msg.params.substr(0, space);
	client.set_username(username);
	if (colon != std::string::npos)
	{
		std::string realname = msg.params.substr(colon + 1);
		client.set_realname(realname);
	}
}

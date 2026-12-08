/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CmdMessage.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:48:12 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 13:01:36 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandHandler.hpp"
#include "../inc/Server.hpp"
#include "../inc/replies.hpp"
#include "../inc/CommandUtils.hpp"
#include <cstdlib>

void CommandHandler::handlePrivmsg(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NORECIPIENT, "PRIVMSG :No recipient given (PRIVMSG)");
		return;
	}
	
	//Extrait le destinataire
	std::string targetName;
	std::string message;
	size_t space = msg.params.find(" ");
	if (space != std::string::npos)
	{
		targetName = msg.params.substr(0, space);
		message = msg.params.substr(space + 1);
	}
	else
		targetName = msg.params;
	//Message vide
	if (message.empty())
	{
		sendError(client, ERR_NOTEXTTOSEND, ":No text to send");
		return;
	}
	/*destinataire channel*/
	if (targetName[0] == '#')
	{	
		Channel* channel = getMemberChannel(server, client, targetName);
		if (!channel)
			return;
		//Envoi du message au channel hors emetreur
		channel->broadcast(":" + client.get_nickname() + " PRIVMSG " + targetName + " " + message + "\r\n", client.get_fd());
	}
	/*MP*/
	else
	{
		Client* target = server.getClientByNickName(targetName);
		if(!target)
		{
			sendError(client, ERR_NOSUCHNICK, targetName + " :No such nick");
			return;
		}
		target->addToReceptionBuffer(":" + client.get_nickname() + " PRIVMSG " + targetName + " " + message + "\r\n");
	}
}


void CommandHandler::handlePing(Server& server, Client& client, const t_msg &msg)
{
	(void)server;
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "PING :Not enough parameters");
		return;
	}
	client.addToReceptionBuffer(":ircserv PONG " + msg.params + "\r\n");	
}

void CommandHandler::handleQuit(Server& server, Client& client, const t_msg &msg)
{
	std::string reason;
	if (msg.params.empty())
		reason = "Leaving";	
	else 
		reason = msg.params;
	if(!reason.empty() && reason[0] == ':')
		reason = reason.substr(1);
	server.disconnectClient(client.get_fd(), &client,reason);
}

void CommandHandler::handleWho(Server& server, Client& client, const t_msg &msg)
{
	(void)server;
	std::string mask = msg.params;
	size_t space = mask.find(' ');
	if (space != std::string::npos)
		mask = mask.substr(0, space);
	client.addToReceptionBuffer(":ircserv 315 " + client.get_nickname() + " " + mask + " :End of WHO list\r\n");
}
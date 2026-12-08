/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CmdChannel.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:47:57 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 13:01:30 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandHandler.hpp"
#include "../inc/Server.hpp"
#include "../inc/replies.hpp"
#include "../inc/CommandUtils.hpp"
#include <cstdlib>

void CommandHandler::handleJoin(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "JOIN :Not enough parameters");
		return;
	}
	if (msg.params[0] != '#')
	{
		sendError(client, ERR_NOSUCHCHANNEL, msg.params + " :No such channel");
		return;
	}
	
	//Extrait le nom du channel et le mdp le cas echeant
	std::string channelName;
	std::string key;
	size_t space = msg.params.find(" ");
	if (space != std::string::npos)
	{
		channelName = msg.params.substr(0, space);
		key = msg.params.substr(space + 1);
	}
	else
		channelName = msg.params;
	
	//Existance channel?
	Channel* channel = server.getChannel(channelName);
		/*Si n'existe pas on le cree*/
	if (!channel)
	{
		server.createChannel(channelName, &client);
		channel = server.getChannel(channelName);
	}
		/*Si existe on verfie les restrictions*/
	else
	{
		/*vérifier si le mode i(nvite) est actif*/
		if(channel->isInviteOnly() && !channel->isInvited(client.get_fd()))
		{
			sendError(client, ERR_INVITEONLYCHAN, channelName + " :Cannot join channel (+i)");
			return;
		}
		/*vérifier la key*/
		if(!channel->getKey().empty() && channel->getKey() != key)
		{
		sendError(client, ERR_BADCHANNELKEY, channelName + " :Cannot join channel (+k)"); 
			return;
		}
		/*vérifier la limite users*/
		if(channel->getUserLimit() > 0 && channel->getClientCount() >= channel->getUserLimit())
		{
			sendError(client, ERR_CHANNELISFULL, channelName + " :Cannot join channel (+l)");
			return;
		}
		channel->addMember(client.get_fd(),&client);
	}
	/*récupérer le topic*/
	channel->broadcast(":" + client.get_nickname() + " JOIN " + channelName + "\r\n");
	if (channel->getTopic().empty())
		client.addToReceptionBuffer(":ircserv 331 " + client.get_nickname() + " " + channelName + " :No topic is set\r\n");
	else
		client.addToReceptionBuffer(":ircserv 332 " + client.get_nickname() + " " + channelName + " :" + channel->getTopic() + "\r\n");

	/*récupérer la liste des membres (pour envoyer NAMES)*/
	client.addToReceptionBuffer(":ircserv 353 " + client.get_nickname() + " = " + channelName + " :" + channel->getNamesList() + "\r\n");
	client.addToReceptionBuffer(":ircserv 366 " + client.get_nickname() + " " + channelName + " :End of /NAMES list\r\n");
}

void CommandHandler::handlePart(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "PART :Not enough parameters");
		return;
	}
	if (msg.params[0] != '#')
	{
		sendError(client, ERR_NOSUCHCHANNEL, msg.params + " :No such channel");
		return;
	}
	
	//Extrait le nom du channel
	std::string channelName;
	std::string message;
	size_t space = msg.params.find(" ");
	if (space != std::string::npos)
	{
		channelName = msg.params.substr(0, space);
		message = msg.params.substr(space + 1);
	}
	else
		channelName = msg.params;
	
	Channel* channel = getMemberChannel(server, client, channelName);
	if (!channel)
		return;
		
	/*Presence d un message dans la commande PART?*/
	if (!message.empty())
		channel->broadcast(":" + client.get_nickname() + " PART " + channelName + " " + message + "\r\n");
	else
		channel->broadcast(":" + client.get_nickname() + " PART " + channelName + "\r\n");
	
	/*Retrait membre et, le cas echeant le channel*/
	channel->removeUser(client.get_fd());
	server.removeEmptyChan(channelName);
}


void CommandHandler::handleTopic(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "TOPIC :Not enough parameters");
		return;
	}

	/*Extrait le Nickname*/
	std::string channelName;
	std::string newTopic;
	size_t space = msg.params.find(" ");
	if (space == std::string::npos)
		channelName = msg.params;
	else 
	{	
		channelName = msg.params.substr(0, space);
		newTopic = msg.params.substr(space + 1);
	}
	/*retrait des : pour le topic*/
	if (!newTopic.empty() && newTopic[0] == ':')
		newTopic = newTopic.substr(1);
	
	Channel* channel = getMemberChannel(server, client, channelName);
	if (!channel)
		return;
		
	if (space == std::string::npos || space + 1 == msg.params.size())
	{
		if (channel->getTopic().empty())
			client.addToReceptionBuffer(":ircserv 331 " + client.get_nickname() + " " + channelName + " :No topic is set\r\n");
		else
			client.addToReceptionBuffer(":ircserv 332 " + client.get_nickname() + " " + channelName + " :" + channel->getTopic() + "\r\n");
		return;
	}
	
	if (channel->isTopicRestricted() && !checkOperator(client, channel))
		return;
	
	channel->setTopic(newTopic);
	/*Message de TOPIC*/
	channel->broadcast(":" + client.get_nickname() + " TOPIC " + channelName + " :" + newTopic + "\r\n");
}

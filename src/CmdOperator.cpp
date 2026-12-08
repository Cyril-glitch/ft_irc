/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CmdOperator.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:48:23 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 11:59:45 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandHandler.hpp"
#include "../inc/Server.hpp"
#include "../inc/Replies.hpp"
#include "../inc/CommandUtils.hpp"
#include <cstdlib>

void CommandHandler::handleKick(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "KICK :Not enough parameters");
		return;
	}
	if (msg.params[0] != '#')
	{
		sendError(client, ERR_NOSUCHCHANNEL, msg.params + " :No such channel");
		return;
	}
	
	//Extrait le nom du channel
	std::string channelName;
	std::string targetName;
	std::string reason;
	
	size_t spaceOne = msg.params.find(" ");
	if (spaceOne == std::string::npos)
	{
		sendError(client, ERR_NEEDMOREPARAMS, "KICK :Not enough parameters");
		return;
	}
	
	channelName = msg.params.substr(0, spaceOne);
	std::string restOne = msg.params.substr(spaceOne + 1);
	
	size_t spaceTwo = restOne.find(" ");
	if (spaceTwo != std::string::npos)
	{
		targetName = restOne.substr(0, spaceTwo);
		std::string restTwo = restOne.substr(spaceTwo + 1);
		if (!restTwo.empty() && restTwo[0] == ':')
			reason = restTwo.substr(1);
	}
	else
		targetName = restOne;

	Channel* channel = getMemberChannel(server, client, channelName);
	if (!channel || !checkOperator(client, channel))
		return;

	/*Si cible n est pas membre, message d'erreur*/
	Client* target = server.getClientByNickName(targetName);
	if(!target)
	{
		sendError(client, ERR_NOSUCHNICK, targetName + " :No such nick");
		return;
	}
	if (!channel->isMember(target->get_fd()))
	{
		sendError(client, ERR_USERNOTINCHANNEL, targetName + " " + channelName + " :They aren't on that channel");
		return;
	}
	
	/*Message de Kick*/
	if(reason != "")
		channel->broadcast(":" + client.get_nickname() + " KICK " + channelName + " " + targetName + " :" + reason + "\r\n");
	else
		channel->broadcast(":" + client.get_nickname() + " KICK " + channelName + " " + targetName + "\r\n");
	
	/*Retrait membre et, le cas echeant le channel*/
	channel->removeUser(target->get_fd());
	server.removeEmptyChan(channelName);
}

void CommandHandler::handleInvite(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "INVITE :Not enough parameters");
		return;
	}

	/*Extrait le Nickname*/
	std::string targetName;
	std::string channelName;
	size_t space = msg.params.find(" ");

	if (space == std::string::npos)
	{
		sendError(client, ERR_NEEDMOREPARAMS, "INVITE :Not enough parameters");
		return;
	}
	targetName = msg.params.substr(0, space);
	channelName = msg.params.substr(space + 1);
	
	Channel* channel = getMemberChannel(server, client, channelName);
	if (!channel || !checkOperator(client, channel))
		return;
		
	Client* target = server.getClientByNickName(targetName);
	if(!target)
	{
		sendError(client, ERR_NOSUCHNICK, targetName + " :No such nick");
		return;
	}
	if (channel->isMember(target->get_fd()))
	{
		sendError(client, ERR_USERONCHANNEL, targetName + " " + channelName + " :is already on channel");
		return;
	}
	
	/*Message de INVITE*/
	channel->addInvited(target->get_fd(), target);
	client.addToReceptionBuffer(":ircserv 341 " + client.get_nickname() + " " + targetName + " " + channelName + "\r\n");
	target->addToReceptionBuffer(":" + client.get_nickname() + " INVITE " + targetName + " " + channelName + "\r\n");
}


void CommandHandler::handleMode(Server& server, Client& client, const t_msg &msg)
{
	if (msg.params == "")
	{
		sendError(client, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
		return;
	}
	if (msg.params[0] != '#')
	{
		sendError(client, ERR_NOSUCHCHANNEL, msg.params + " :No such channel");
		return;
	}

	size_t spaceOne = msg.params.find(" ");
	std::string channelName;
	if (spaceOne != std::string::npos)
		channelName = msg.params.substr(0, spaceOne);
	else
		channelName = msg.params;

	Channel* channel = getMemberChannel(server, client, channelName);
	if (!channel)
		return;
	
	/*Mode?*/
	if (spaceOne == std::string::npos || msg.params.find_first_not_of(' ', spaceOne) == std::string::npos)
	{
		client.addToReceptionBuffer(":ircserv 324 " + client.get_nickname() + " " + channelName + " " + channel->getModeString() + "\r\n");
		return;
	}
	std::string mode;
	std::string param;
	std::string restOne = msg.params.substr(spaceOne + 1);
	size_t spaceTwo = restOne.find(" ");
	if (spaceTwo != std::string::npos)
	{
		mode = restOne.substr(0, spaceTwo);
		std::string restTwo = restOne.substr(spaceTwo + 1);
		if (!restTwo.empty())
			param = restTwo;
	}
	else
		mode = restOne;

	if (!checkOperator(client, channel))
		return;

	/*handle mode*/
	if (mode == "+i")
		modeInvite(client, channel, true);
	else if (mode == "-i")
		modeInvite(client, channel, false);
	else if (mode == "+t")
		modeTopic(client, channel, true);
	else if (mode == "-t")
		modeTopic(client, channel, false);
	else if (mode == "+k")
		modeKey(client, channel, true, param);
	else if (mode == "-k")
		modeKey(client, channel, false, param);
	else if (mode == "+l")
		modeLimit(client, channel, true, param);
	else if (mode == "-l")
		modeLimit(client, channel, false, param);
	else if (mode == "+o")
		modeOperator(server, client, channel, true, param);
	else if (mode == "-o")
		modeOperator(server, client, channel, false, param);
	else
		sendError(client, ERR_UNKNOWNMODE, mode + " :is unknown mode char");
}


void CommandHandler::modeKey(Client& client, Channel* channel, bool adding, const std::string &param)
{
	if (adding)
	{
		if (param.empty())
		{
			sendError(client, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
			return;
		}
		channel->setKey(param);
		channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + " +k " + param + "\r\n");
	}
	else
	{
		channel->setKey("");
		channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + " -k\r\n");
	}
}

void CommandHandler::modeLimit(Client& client, Channel* channel, bool adding, const std::string &param)
{
	if (adding)
	{
		int limit = atoi(param.c_str());
		if (param.empty() || limit <= 0)
		{
			sendError(client, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
			return;
		}
		channel->setUserLimit(limit);
		channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + " +l " + param + "\r\n");
	}
	else
	{
		channel->setUserLimit(0);
		channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + " -l\r\n");
	}
}

void CommandHandler::modeOperator(Server& server, Client& client, Channel* channel, bool adding, const std::string &param)
{
	if (param.empty())
	{
		sendError(client, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
		return;
	}
	Client* target = server.getClientByNickName(param);
	if (!target)
	{
		sendError(client, ERR_NOSUCHNICK, param + " :No such nick");
		return;
	}
	if (!channel->isMember(target->get_fd()))
	{
		sendError(client, ERR_USERNOTINCHANNEL, param + " " + channel->getName() + " :They aren't on that channel");
		return;
	}
	if (adding)
		channel->addOperator(target->get_fd(), target);
	else
		channel->removeOperator(target->get_fd());
	channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + (adding ? " +o " : " -o ") + param + "\r\n");
}

void CommandHandler::modeInvite(Client& client, Channel* channel, bool adding)
{
	channel->setInviteOnly(adding);
	channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + (adding ? " +i" : " -i") + "\r\n");
}

void CommandHandler::modeTopic(Client& client, Channel* channel, bool adding)
{
	channel->setTopicRestricted(adding);
	channel->broadcast(":" + client.get_nickname() + " MODE " + channel->getName() + (adding ? " +t" : " -t") + "\r\n");
}

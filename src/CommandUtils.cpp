/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CommandUtils.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 11:48:39 by gbenaroc          #+#    #+#             */
/*   Updated: 2026/12/08 13:01:23 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/CommandUtils.hpp"
#include "../inc/Server.hpp"
#include "../inc/replies.hpp"

void sendError(Client &client, const std::string &code, const std::string &msg)
{
	std::string nick = client.get_nickname();
	if (nick.empty())
		nick = "*";
	client.addToReceptionBuffer(":ircserv " + code + " " + nick + " " + msg + "\r\n");
}

Channel* getMemberChannel(Server &server, Client &client, const std::string &channelName)
{
	Channel* channel = server.getChannel(channelName);
	if (!channel)
	{
		sendError(client, ERR_NOSUCHCHANNEL, channelName + " :No such channel");
		return NULL;
	}
	if (!channel->isMember(client.get_fd()))
	{
		sendError(client, ERR_NOTONCHANNEL, channelName + " :You're not on that channel");
		return NULL;
	}
	return channel;
}

bool checkOperator(Client &client, Channel *channel)
{
	if (channel->isOperator(client.get_fd()))
		return true;
	sendError(client, ERR_CHANOPRIVSNEEDED, channel->getName() + " :You're not channel operator");
	return false;
}
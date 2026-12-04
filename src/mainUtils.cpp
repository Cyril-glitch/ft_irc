/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   mainUtils.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbenaroc <gbenaroc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 20:12:02 by cycolonn          #+#    #+#             */
/*   Updated: 2026/12/04 19:10:41 by gbenaroc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/mainUtils.hpp"

bool	checkArgs(char **av)
{
	std::string port = av[1];
	std::string pass = av[2];

	/*if ((port.find_first_not_of("0123456789") !=  std::string::npos ) || pass.empty()) return false;
	return true;*/

	if (port.empty() || port.size() > 5 || port.find_first_not_of("0123456789") != std::string::npos || pass.empty())
		return false;
	int p = std::atoi(port.c_str());
	if (p < 1 || p > 65535)
		return false;
	return true;
}

void	signalInit(struct sigaction *sa)
{
	std::memset(sa, 0, sizeof(*sa));
	sigemptyset(&sa->sa_mask);
	sa->sa_flags = 0;

	// 1. Ignorer SIGPIPE
	sa->sa_handler = SIG_IGN;
	sigaction(SIGPIPE, sa, NULL);

	// 2. Attraper SIGINT et SIGQUIT
	sa->sa_handler = signalHandler;
	sigaction(SIGINT, sa, NULL);
	sigaction(SIGQUIT, sa, NULL);
}

void signalHandler(int signum)
{
	if (signum == SIGINT || signum == SIGQUIT)
		g_stop = 1;
}
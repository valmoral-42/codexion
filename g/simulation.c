/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:01 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/06 17:33:07 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	do_compiling(t_coder *coder)
{
	print_status(coder, "is compiling");
	pthread_mutex_lock(&coder->mutex);
	coder->compile_counter++;
	coder->last_compile_start = get_time();
	pthread_mutex_unlock(&coder->mutex);
	ft_usleep(coder->params->time_to_compile);
}

static void	do_debugging(t_coder *coder)
{
	print_status(coder, "is debugging");
	ft_usleep(coder->params->time_to_debug);
}

static void	do_refactoring(t_coder *coder)
{
	print_status(coder, "is refactoring");
	ft_usleep(coder->params->time_to_refactor);
}

static int	should_continue_compiling(t_coder *coder)
{
	int	count;

	pthread_mutex_lock(&coder->mutex);
	count = coder->compile_counter;
	pthread_mutex_unlock(&coder->mutex);
	if (count >= coder->params->number_of_compiles_required)
		return (0);
	return (1);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (coder->params->number_of_coders == 1)
	{
		print_status(coder, "has taken a dongle");
		while (check_stop(coder) == 0)
			usleep(1000);
		return (NULL);
	}
	if (coder->id % 2 != 0)
		usleep(1000);
	while (check_stop(coder) == 0 && should_continue_compiling(coder))
	{
		if (take_dongles(coder) == 1)
			break ;
		do_compiling(coder);
		return_dongles(coder);
		if (check_stop(coder) == 1)
			break ;
		do_debugging(coder);
		do_refactoring(coder);
	}
	return (NULL);
}

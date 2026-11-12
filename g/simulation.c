/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:01 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/12 17:11:06 by valmoral         ###   ########.fr       */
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

static void	do_post_compile(t_coder *coder)
{
	print_status(coder, "is debugging");
	ft_usleep(coder->params->time_to_debug);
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
		do_post_compile(coder);
	}
	return (NULL);
}

void	run_simulation(t_data *data)
{
	pthread_t	mon;
	pthread_t	*th;
	int			i;

	th = malloc(data->params.number_of_coders * sizeof(pthread_t));
	if (!th)
		return ;
	data->params.start_time = get_time();
	i = -1;
	while (++i < data->params.number_of_coders)
		data->coders[i].last_compile_start = data->params.start_time;
	pthread_create(&mon, NULL, monitor_routine, data);
	i = -1;
	while (++i < data->params.number_of_coders)
		pthread_create(&th[i], NULL, coder_routine, &data->coders[i]);
	pthread_join(mon, NULL);
	i = -1;
	while (++i < data->params.number_of_coders)
		pthread_join(th[i], NULL);
	free(th);
}
